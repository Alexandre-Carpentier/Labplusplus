#include "AcquisitionSession.h"
#include "cMeasurementmanager.h"
#include "cNiDaq.h"
#include "cNiDaqsim.h"
#include "nidaq_ptr.h"
#include "cSupplysim.h"
#include "cSupplyrssim.h"
#include "cOscopesim.h"
#include "cSignalTable.h"
#include <stdexcept>

namespace
{
    std::vector<int> events;
    int tasks = 0;
    int cleared = 0;
    int output = -1;
    bool thermocoupleConfigured = false;
    int handles[3]{};

    class Probe final : public cSupplysim
    {
    public:
        explicit Probe(int number) : number(number) {}
        int launch_device() override
        {
            events.push_back(number);
            return number == 2 ? -1 : 0;
        }
        void stop_device() override { events.push_back(-number); }
    private:
        int number;
    };

    void Check(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    void InstallDaqMocks()
    {
        mDAQmxSelfTestDevice = [](const char*) -> int32 { return 0; };
        mDAQmxCreateTask = [](const char*, TaskHandle* task) -> int32 {
            *task = &handles[tasks++];
            return 0;
        };
        mDAQmxStartTask = mDAQmxStopTask = [](TaskHandle task) -> int32 { return task ? 0 : -1; };
        mDAQmxClearTask = [](TaskHandle) -> int32 { ++cleared; return 0; };
        mDAQmxCreateAIVoltageChan = [](TaskHandle, const char*, const char*, int32, double, double,
            int32, const char*) -> int32 { return 0; };
        mDAQmxCreateAIThrmcplChan = [](TaskHandle, const char*, const char*, double minimum, double maximum,
            int32, int32 type, int32, double, const char*) -> int32 {
            thermocoupleConfigured = minimum == -30 && maximum == 350 && type == DAQmx_Val_K_Type_TC;
            return 0;
        };
        mDAQmxCreateDIChan = mDAQmxCreateDOChan =
            [](TaskHandle, const char*, const char*, int32) -> int32 { return 0; };
        mDAQmxReadAnalogF64 = [](TaskHandle, int32 samples, double, bool32, double* values,
            uInt32 size, int32* read, bool32*) -> int32 {
            if (size != 2 * samples)
                return -1;
            for (int i = 0; i < samples; ++i)
            {
                values[i] = i;
                values[samples + i] = 100 + i;
            }
            *read = samples;
            return 0;
        };
        mDAQmxReadDigitalLines = [](TaskHandle task, int32, double, bool32, uInt8* data,
            uInt32, int32* read, int32* bytes, bool32*) -> int32 {
            *read = *bytes = 1;
            *data = task == &handles[1] ? 1 : 0;
            return 0;
        };
        mDAQmxWriteDigitalLines = [](TaskHandle task, int32, bool32, double, bool32,
            const uInt8* data, int32* written, bool32*) -> int32 {
            Check(task == &handles[2], "Digital input received a write");
            output = *data;
            *written = 1;
            return 0;
        };
    }

    CURRENT_DEVICE_CONFIG_STRUCT DaqConfig()
    {
        CURRENT_DEVICE_CONFIG_STRUCT config{};
        config.device_enabled = true;
        config.device_name = config.device_addr = "Dev1";
        config.chan_number = 5;
        config.channel_enabled = {true, false, true, true, true};
        config.channel_mode = {CHANANALOG, CHANANALOG, CHANDIGITAL, CHANANALOG, CHANDIGITAL};
        config.channel_permision = {CHANREAD, CHANREAD, CHANREAD, CHANREAD, CHANWRITE};
        config.channel_name = {"a", "unused", "in", "b", "out"};
        config.channel_type[0] = "Voltage";
        config.channel_type[3] = "Thermocouple";
        config.channel_tc_type[3] = "K";
        config.channel_tc_min[3] = "-30";
        config.channel_tc_max[3] = "350";
        config.digital_channel_type[2] = "Input";
        config.digital_channel_type[4] = "Output";
        config.channel_linearize_slope[0] = "1";
        config.channel_linearize_slope[3] = "2";
        config.channel_linearize_shift[3] = "4";
        return config;
    }

    CURRENT_DEVICE_CONFIG_STRUCT Simulated(const char* name)
    {
        CURRENT_DEVICE_CONFIG_STRUCT settings{};
        settings.device_name = name;
        settings.device_addr = "Simulated";
        settings.device_enabled = true;
        return settings;
    }

    void TestMixedSession()
    {
        InstallDaqMocks();
        cMeasurementmanager manager;
        cMeasurement* scope = new cOscopesim;
        manager.set_measurement(scope);
        DeviceRegistry registry;
        registry.Register({"NI-DAQ", L"NI-DAQ", "Volt", 32, 16,
            [] { return std::make_unique<cNiDaq>(); }, {}}, DaqConfig);
        registry.Register({"2280S", L"2280S", "Volt", 1, 1, {},
            [] { return std::make_unique<cSupplysim>(); }}, [] { return Simulated("2280S"); });
        registry.Register({"RS6005P", L"RS6005P", "Volt", 1, 1, {},
            [] { return std::make_unique<cSupplyrssim>(); }}, [] { return Simulated("RS6005P"); });
        registry.Register({"scope"}, [] { return Simulated("scope"); }, [&] { return manager.Retain(scope); });
        registry.Register({"disabled"}, [] { return CURRENT_DEVICE_CONFIG_STRUCT{}; });

        AcquisitionSession session;
        session.Start(registry.Prepare());
        const auto& devices = session.Devices();
        Check(devices.size() == 4 && devices.back() == scope, "Legacy and new drivers must coexist");
        Check(thermocoupleConfigured, "Thermocouple settings were lost");
        Check(session.ChannelCount() == 9, "Wrong graph width");
        manager.DestroySubsystem(scope);
        Check(devices.back()->read().buffer_size == 1, "The session lost its legacy lease");
        auto row = devices[0]->read();
        Check(row.buffer_size == 4 && row.buffer[0] == 0.5 && row.buffer[1] == 1
            && row.buffer[2] == 205 && row.buffer[3] == 0, "Incorrect channel order or scaling");
        auto frames = devices[0]->read_multiple();
        Check(frames.size() == 4 && frames[1].back() == 1 && frames[2][4] == 212, "Incorrect DAQ frames");
        double command = 1;
        devices[0]->set(&command, 1);
        Check(output == 1, "Digital output command missing");
        devices[1]->set(&command, 1);
        auto supply = devices[1]->read_multiple();
        Check(supply.size() == 2 && supply[1].front() == supply[1].back()
            && supply[1].front() < 2 && devices[2]->read().buffer[1] > 2, "Supply routing error");
        session.Stop();
        session.Stop();
        Check(devices.empty() && cleared == 3, "DAQ tasks were not cleared exactly once");
    }

    void TestSimulatedDaqAndLegacySupply()
    {
        DeviceRegistry registry;
        cMeasurementmanager manager;
        cMeasurement* supply = new cSupplysim;
        manager.set_measurement(supply);
        auto settings = Simulated("Simulated");
        settings.channel_enabled = {false, true, false, true};
        registry.Register({"NI-DAQ", L"NI-DAQ", "Volt", 32, 16, {},
            [] { return std::make_unique<cNiDaqsim>(); }}, [&] { return settings; });
        registry.Register({"2280S"}, [] { return Simulated("2280S"); }, [&] { return manager.Retain(supply); });

        AcquisitionSession session;
        session.Start(registry.Prepare());
        auto id = session.Devices().front()->InstanceId();
        settings.channel_enabled[0] = true;
        Check(session.Devices().front()->read_multiple().size() == 2, "Running configuration changed");
        session.Stop();
        session.Start(registry.Prepare());
        Check(session.Devices().front()->InstanceId() != id && session.Devices().back() == supply
            && session.ChannelCount() == 5, "Restart did not refresh the simulated configuration");
        session.Stop();
        manager.DestroySubsystem(supply);
    }

    void TestRollback()
    {
        AcquisitionSession session;
        try
        {
            session.Start({std::make_shared<Probe>(1), std::make_shared<Probe>(2), std::make_shared<Probe>(3)});
            Check(false, "Failed launch succeeded");
        }
        catch (const std::runtime_error&)
        {
            Check(events == std::vector<int>{1, 2, -2, -1}, "Incorrect rollback order");
        }
        Check(session.Devices().empty(), "Failed session still active");
        session.Start({std::make_shared<Probe>(3)});
        session.Stop();
        Check(events.back() == -3, "Restart after rollback failed");
    }

    void TestSignalGroups()
    {
        cSignalTable table;
        table.slot_register_range(2, SignalGroup::Rs6005);
        table.slot_register(SignalGroup::Scope);
        table.slot_register_range(2, SignalGroup::Keithley2280);
        table.slot_register_range(4, DAQ_INSTR);
        auto channels = table.get_signal_table();
        auto it = channels.begin();
        std::advance(it, 4);
        Check(it->id == SignalGroup::Keithley2280, "Legend order differs from polling order");
        table.slot_remove_range(SignalGroup::Rs6005);
        Check(table.get_slot_signal_count(SignalGroup::Keithley2280) == 2
            && table.get_slot_signal_count(SignalGroup::Scope) == 1, "Removing RS6005P changed another device");
    }
}

int main()
{
    try
    {
        TestMixedSession();
        TestRollback();
        TestSimulatedDaqAndLegacySupply();
        TestSignalGroups();
    }
    catch (const std::exception& error)
    {
        std::cerr << "[!]" << error.what() << ".\n";
        return 1;
    }
}
