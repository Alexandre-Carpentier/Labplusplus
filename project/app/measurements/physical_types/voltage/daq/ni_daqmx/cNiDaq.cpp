/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cNiDaq.h"

#include "cMeasurement.h"
#include <string>
#include <stdexcept>
#include <print>
#include <wx/log.h>

typedef int32(*DAQmxSelfTestDevice_)(const char deviceName[]);
typedef int32(*DAQmxGetDevAISupportedMeasTypes_)(const char device[], int32* data, uInt32 arraySizeInElements);
typedef int32(*DAQmxGetDevProductType_)(const char device[], char* data, uInt32 bufferSize);
typedef int32(*DAQmxGetDevChassisModuleDevNames_)(const char device[], char* data, uInt32 bufferSize);
typedef int32(*DAQmxCreateTask_)(const char taskName[], TaskHandle* taskHandle);
typedef int32(*DAQmxCreateAIVoltageChan_)(TaskHandle taskHandle, const char physicalChannel[], const char nameToAssignToChannel[], int32 terminalConfig, float64 minVal, float64 maxVal, int32 units, const char customScaleName[]);
typedef int32(*DAQmxStartTask_)(TaskHandle taskHandle);
typedef int32(*DAQmxStopTask_)(TaskHandle taskHandle);
typedef int32(*DAQmxClearTask_)(TaskHandle taskHandle);
typedef int32(*DAQmxCreateAIThrmcplChan_)(TaskHandle taskHandle, const char physicalChannel[], const char nameToAssignToChannel[], float64 minVal, float64 maxVal, int32 units, int32 thermocoupleType, int32 cjcSource, float64 cjcVal, const char cjcChannel[]);
typedef int32(*DAQmxCreateAIThrmstrChanIex_)(TaskHandle taskHandle, const char physicalChannel[], const char nameToAssignToChannel[], float64 minVal, float64 maxVal, int32 units, int32 resistanceConfig, int32 currentExcitSource, float64 currentExcitVal, float64 a, float64 b, float64 c);
typedef int32(*DAQmxCreateDIChan_)(TaskHandle taskHandle, const char lines[], const char nameToAssignToLines[], int32 lineGrouping);
typedef int32(*DAQmxCreateDOChan_)(TaskHandle taskHandle, const char lines[], const char nameToAssignToLines[], int32 lineGrouping);
typedef int32(*DAQmxGetTaskChannels_)(TaskHandle taskHandle, char* data, uInt32 bufferSize);
typedef int32(*DAQmxGetAIMeasType_)(TaskHandle taskHandle, const char channel[], int32* data);
typedef int32(*DAQmxReadAnalogF64_)(TaskHandle taskHandle, int32 numSampsPerChan, float64 timeout, bool32 fillMode, float64 readArray[], uInt32 arraySizeInSamps, int32* sampsPerChanRead, bool32* reserved);
typedef int32(*DAQmxReadDigitalLines_)(TaskHandle taskHandle, int32 numSampsPerChan, float64 timeout, bool32 fillMode, uInt8 readArray[], uInt32 arraySizeInBytes, int32* sampsPerChanRead, int32* numBytesPerSamp, bool32* reserved);
typedef int32(*DAQmxWriteDigitalLines_)(TaskHandle taskHandle, int32 numSampsPerChan, bool32 autoStart, float64 timeout, bool32 dataLayout, const uInt8 writeArray[], int32* sampsPerChanWritten, bool32* reserved);
typedef int32(*DAQmxGetTaskNumChans_)(TaskHandle taskHandle, uInt32* data);

typedef int32 (*DAQmxGetDevProductCategory_)(const char device[], int32* data);
typedef int32(*DAQmxGetDevDOLines_)(const char device[], char* data, uInt32 bufferSize);
typedef int32(*DAQmxGetSysDevNames_)(char* data, uInt32 bufferSize);
typedef int32(*DAQmxGetDevAIPhysicalChans_)(const char device[], char* data, uInt32 bufferSize);

typedef int32(*DAQmxCfgSampClkTiming_)(TaskHandle taskHandle, const char source[], float64 rate, int32 activeEdge, int32 sampleMode, uInt64 sampsPerChan);

extern DAQmxSelfTestDevice_ mDAQmxSelfTestDevice;
extern DAQmxGetDevAISupportedMeasTypes_ mDAQmxGetDevAISupportedMeasTypes;
extern DAQmxGetDevProductType_ mDAQmxGetDevProductType;
extern DAQmxGetDevChassisModuleDevNames_ mDAQmxGetDevChassisModuleDevNames;
extern DAQmxCreateTask_ mDAQmxCreateTask;
extern DAQmxCreateAIVoltageChan_ mDAQmxCreateAIVoltageChan;
extern DAQmxStartTask_ mDAQmxStartTask;
extern DAQmxStopTask_ mDAQmxStopTask;
extern DAQmxClearTask_ mDAQmxClearTask;
extern DAQmxCreateAIThrmcplChan_ mDAQmxCreateAIThrmcplChan;
extern DAQmxCreateAIThrmstrChanIex_ mDAQmxCreateAIThrmstrChanIex;
extern DAQmxCreateDIChan_ mDAQmxCreateDIChan;
extern DAQmxCreateDOChan_ mDAQmxCreateDOChan;
extern DAQmxGetTaskChannels_ mDAQmxGetTaskChannels;
extern DAQmxGetAIMeasType_ mDAQmxGetAIMeasType;
extern DAQmxReadAnalogF64_ mDAQmxReadAnalogF64;
extern DAQmxReadDigitalLines_ mDAQmxReadDigitalLines;
extern DAQmxWriteDigitalLines_ mDAQmxWriteDigitalLines;
extern DAQmxGetTaskNumChans_ mDAQmxGetTaskNumChans;

extern DAQmxGetDevProductCategory_ mDAQmxGetDevProductCategory;

extern DAQmxGetDevDOLines_ mDAQmxGetDevDOLines;
extern DAQmxGetSysDevNames_ mDAQmxGetSysDevNames;
extern DAQmxGetDevAIPhysicalChans_ mDAQmxGetDevAIPhysicalChans;

extern DAQmxCfgSampClkTiming_ mDAQmxCfgSampClkTiming;

cNiDaq::cNiDaq() = default;

std::string cNiDaq::device_name() { return std::string("NI-DAQ"); }
MEAS_TYPE cNiDaq::device_type() { return DAQ_INSTR; };
size_t cNiDaq::chan_count()
{
    size_t nb_sig = 0;
    for (auto enable : config_struct_.channel_enabled)
    {
        if (enable == true)
        {
            nb_sig++;
        }
    }
    return nb_sig;
}

size_t cNiDaq::chan_read_count()
{
    size_t nb_sig = 0;
    int index = 0;
    for (auto enable : config_struct_.channel_enabled)
    {
        if (enable == true)
        {
            if(config_struct_.channel_permision[index] == CHANREAD)
                nb_sig++;
        }
        index++;
    }
    return nb_sig;
}

size_t cNiDaq::chan_write_count()
{
    size_t nb_sig = 0;
    int index = 0;
    for (auto enable : config_struct_.channel_enabled)
    {
        if (enable == true)
        {
            if (config_struct_.channel_permision[index] == CHANWRITE)
                nb_sig++;
        }
        index++;
    }
    return nb_sig;
}

void cNiDaq::set_configuration_struct(CURRENT_DEVICE_CONFIG_STRUCT *config_struct)
{
    config_struct_ = *config_struct;
    const auto& enabled = config_struct_.channel_enabled;
    if (enabled.size() > max_chan_number)
        throw std::invalid_argument("NI-DAQ channel limit exceeded.");
    for (size_t channel = 0; channel < enabled.size(); ++channel)
    {
        if (!enabled[channel])
            continue;
        if (channel >= config_struct_.channel_mode.size() || channel >= config_struct_.channel_permision.size()
            || channel >= config_struct_.channel_name.size())
            throw std::invalid_argument("Incomplete NI-DAQ channel settings.");

        slopes[channel] = 1.0;
        shifts[channel] = 0.0;
        if (config_struct_.channel_mode[channel] == CHANANALOG)
        {
            config_struct_.channel_linearize_slope[channel].ToCDouble(&slopes[channel]);
            config_struct_.channel_linearize_shift[channel].ToCDouble(&shifts[channel]);
        }
    }
}

int cNiDaq::launch_device()
{
    if (config_struct_.device_name.empty() || !mDAQmxSelfTestDevice || !chan_count())
        return -1;

    if (mDAQmxSelfTestDevice(config_struct_.device_name) < 0)
    {
        MessageBox(0, 0, L"DAQmxSelfTestDevice Failed", 0);
        return -1;
    }

    int analog_count = 0;
    auto DAQret = mDAQmxCreateTask("", &analog_taskHandle);
    if (DAQret < 0)
    {
        MessageBox(0, 0, L"DAQmxCreateTask for analog channels Failed", 0);
        return -1;
    }

    for (size_t c = 0; c < config_struct_.channel_enabled.size(); ++c)
    {
        if (config_struct_.channel_enabled[c] == true)
        {
            std::string name;
            std::string chan;

            wxString wxName = config_struct_.channel_name.at(c);
            name = wxName.ToStdString();

            wxString wxChan = config_struct_.channel_physical_name[c];
            chan = wxChan.ToStdString();


            if (config_struct_.channel_mode.at(c) == CHANANALOG)
            {
                analog_count++;
                // Voltage
                // 
                // Create an appropriate chan with DAQmxCreateAIVoltageChan()
                if (config_struct_.channel_type[c].compare(L"Voltage") == 0)
                {
                    int DAQ_pinmode = DAQmx_Val_RSE;
                    if (config_struct_.channel_mode_type[c].compare("Grounded") == 0)
                    {
                        DAQ_pinmode = DAQmx_Val_RSE;
                    }
                    if (config_struct_.channel_mode_type[c].compare("Differential") == 0)
                    {
                        DAQ_pinmode = DAQmx_Val_Diff;
                    }
                    if (config_struct_.channel_mode_type[c].compare("NRSE") == 0)
                    {
                        DAQ_pinmode = DAQmx_Val_NRSE;
                    }
                    if (config_struct_.channel_mode_type[c].compare("Pseudo Diff") == 0)
                    {
                        DAQ_pinmode = DAQmx_Val_PseudoDiff;
                    }

                    double min_range = 0.0;
                    config_struct_.channel_min[c].ToCDouble(&min_range);
                    double max_range = 0.0;
                    config_struct_.channel_max[c].ToCDouble(&max_range);


                    DAQret = mDAQmxCreateAIVoltageChan(
                        analog_taskHandle,
                        chan.c_str(), // DEV1/ai0
                        name.c_str(), // Chan0
                        DAQ_pinmode, // RSE/Differential/...
                        min_range, // -10V
                        max_range, // +10V
                        DAQmx_Val_Volts, // return Volt or custom scale
                        NULL);

                    if (DAQret < 0)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIVoltageChan() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return -1;
                    }

                    // If mDAQmxCfgSampClkTiming used: hardware add to the buffer values continuously
                    // If not: the buffer is filled on demand
                    // 
                    // DAQmx_Val_FiniteSamps		    Acquire or generate a finite number of samples.
                    // DAQmx_Val_ContSamps		        Acquire or generate samples until you stop the task.
                    // DAQmx_Val_HWTimedSinglePoint     Acquire or generate samples continuously using hardware timing without a buffer. Hardware timed single point sample mode is supported only for the sample clock and change detection timing types.
                    //DAQret = mDAQmxCfgSampClkTiming(analog_taskHandle, NULL, 10000.0, DAQmx_Val_Rising, DAQmx_Val_ContSamps, 10000);
                    //std::print("DAQret returned: {}\n", static_cast<int32_t>(DAQret));

                }

                // Thermocouple
                // 
                // Create an appropriate chan with DAQmxCreateAIThrmcplChan()
                if (config_struct_.channel_type[c].compare(L"Thermocouple") == 0)
                {
                    double minimum = 0.0, maximum = 0.0;
                    if (!config_struct_.channel_tc_min[c].ToCDouble(&minimum)
                        || !config_struct_.channel_tc_max[c].ToCDouble(&maximum) || minimum >= maximum)
                        return -1;
                    DAQret = mDAQmxCreateAIThrmcplChan(
                        analog_taskHandle,
                        chan.c_str(),           // DEV1/ai0
                        name.c_str(),           // Chan0
                        minimum, maximum, DAQmx_Val_DegC,
                        config_struct_.channel_tc_type[c] == "K" ? DAQmx_Val_K_Type_TC : DAQmx_Val_T_Type_TC,
                        DAQmx_Val_BuiltIn,      // Built in cold junction measurement because it is easier
                        0,                      // not used
                        ""                      // not used
                    );

                    if (DAQret < 0)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIThrmcplChan() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return -1;
                    }

                }

                // Thermistance
                // 
                // Create an appropriate chan with DAQmxCreateAIThrmcplChan()
                if (config_struct_.channel_type[c].compare(L"Thermistance") == 0)
                {
                    DAQret = mDAQmxCreateAIThrmstrChanIex(
                        analog_taskHandle,
                        chan.c_str(),           // DEV1/ai0
                        name.c_str(),           // Chan0
                        -100,                   // -100°C min
                        200,                    // 200°C max
                        DAQmx_Val_DegC,
                        DAQmx_Val_2Wire,
                        DAQmx_Val_Internal,
                        0.001,                  // Current to flow into thermistance
                        0.1,                    // Steinhart equation A
                        0.2,                    // Steinhart equation B
                        0.3                     // Steinhart equation C
                    );

                    if (DAQret < 0)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIThrmstrChanIex() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return -1;
                    }

                }
            }
            else if (config_struct_.channel_mode.at(c) == CHANDIGITAL)
            {
                DAQret = mDAQmxCreateTask("", &digital_taskHandle[c]);
                if (DAQret < 0)
                {
                    MessageBox(0, 0, L"DAQmxCreateTask for digital channels Failed", 0);
                    return -1;
                }


                // Digital in
                // 
                // Create an appropriate chan with DAQmxCreateDIChan()
                if (config_struct_.digital_channel_type[c].compare(L"Input") == 0)
                {
                    DAQret = mDAQmxCreateDIChan(
                        digital_taskHandle[c],
                        chan.c_str(),           // DEV1/ai0
                        name.c_str(),           // Digital 0
                        DAQmx_Val_ChanPerLine   // lineGrouping:  DAQmx_Val_ChanPerLine/ DAQmx_Val_ChanForAllLines              
                    );

                    if (DAQret < 0)
                    {
                        MessageBox(0, 0, L"DAQmxCreateDIChan() Failed", 0);
                        mDAQmxClearTask(digital_taskHandle[c]);
                        digital_taskHandle[c] = nullptr;
                        return -1;
                    }
                }
                // Digital out
                // 
                // Create an appropriate chan with DAQmxCreateDOChan()
                if (config_struct_.digital_channel_type[c].compare(L"Output") == 0)
                {
                    DAQret = mDAQmxCreateDOChan(
                        digital_taskHandle[c],
                        chan.c_str(),           // DEV1/ai0
                        name.c_str(),           // Digital 0
                        DAQmx_Val_ChanForAllLines/* DAQmx_Val_ChanPerLine */  // lineGrouping:  DAQmx_Val_ChanPerLine/ DAQmx_Val_ChanForAllLines              
                    );

                    if (DAQret < 0)
                    {
                        MessageBox(0, 0, L"DAQmxCreateDOChan() Failed", 0);
                        mDAQmxClearTask(digital_taskHandle[c]);
                        digital_taskHandle[c] = nullptr;
                        return -1;
                    }
                }
            }
        }
    }

    if (analog_count > 0)
    {
        DAQret = mDAQmxStartTask(analog_taskHandle);
        if (DAQret < 0)
        {
            MessageBox(0, 0, L"DAQmxStartTask Failed", 0);
            mDAQmxStopTask(analog_taskHandle);
            mDAQmxClearTask(analog_taskHandle);
            analog_taskHandle = nullptr;
            return -1;
        }
    }
    else { mDAQmxClearTask(analog_taskHandle); analog_taskHandle = nullptr; }

    for (auto task : digital_taskHandle)
    {
        if (task && mDAQmxStartTask(task) < 0)
            return -1;
    }

    return 0;
}

// DAQmx groups analog samples by task channel. Digital lines each have a separate task.
bool cNiDaq::ReadChannels(int samples)
{
    size_t analogCount = 0;
    for (size_t channel = 0; channel < config_struct_.channel_enabled.size(); ++channel)
    {
        if (!config_struct_.channel_enabled[channel])
            continue;
        if (config_struct_.channel_mode[channel] == CHANANALOG)
        {
            ++analogCount;
            continue;
        }

        uInt8 value{};
        int32 count{}, bytes{};
        if (mDAQmxReadDigitalLines(digital_taskHandle[channel], 1, 2.0, DAQmx_Val_GroupByChannel,
            &value, 1, &count, &bytes, nullptr) < 0 || count != 1)
            return false;
        digitalSamples[channel] = value;
    }

    if (!analogCount)
        return true;
    analogSamples.resize(analogCount * samples);
    int32 count{};
    return mDAQmxReadAnalogF64(analog_taskHandle, samples, 2.0, DAQmx_Val_GroupByChannel,
        analogSamples.data(), static_cast<uInt32>(analogSamples.size()), &count, nullptr) >= 0
        && count == samples;
}

double cNiDaq::AnalogValue(size_t channel, size_t offset) const
{
    return slopes[channel] * analogSamples[offset] + shifts[channel];
}

DATAS cNiDaq::read()
{
    DATAS result;
    if (!ReadChannels(2))
        return result;

    size_t offset = 0;
    for (size_t channel = 0; channel < config_struct_.channel_enabled.size(); ++channel)
    {
        if (!config_struct_.channel_enabled[channel])
            continue;
        double value = digitalSamples[channel];
        if (config_struct_.channel_mode[channel] == CHANANALOG)
        {
            value = (AnalogValue(channel, offset) + AnalogValue(channel, offset + 1)) / 2.0;
            offset += 2;
        }
        result.buffer[result.buffer_size++] = value;
    }
    return result;
}

CHUNKS cNiDaq::read_multiple()
{
    if (!ReadChannels(MAX_FRAME))
        return {};
    CHUNKS result(chan_count());
    size_t offset = 0, output = 0;
    for (size_t channel = 0; channel < config_struct_.channel_enabled.size(); ++channel)
    {
        if (!config_struct_.channel_enabled[channel])
            continue;
        auto& frame = result[output++];
        if (config_struct_.channel_mode[channel] == CHANANALOG)
        {
            for (auto& sample : frame)
                sample = AnalogValue(channel, offset++);
        }
        else
            frame.fill(digitalSamples[channel]);
    }
    return result;
}

void cNiDaq::set(double* value, size_t length)
{
    if (!value || length != chan_write_count())
        return;

    size_t output = 0;
    for (size_t channel = 0; channel < config_struct_.channel_enabled.size(); ++channel)
    {
        if (!digital_taskHandle[channel] || config_struct_.channel_permision[channel] != CHANWRITE)
            continue;
        const uInt8 command = value[output++] > 0.0 ? 1 : 0;
        int32 written{};
        if (mDAQmxWriteDigitalLines(digital_taskHandle[channel], 1, true, 2.0, DAQmx_Val_GroupByChannel,
            &command, &written, nullptr) < 0 || written != 1)
            std::cerr << "[!]NI-DAQ digital write failed.\n";
    }
}

void cNiDaq::stop_device()
{
    const auto release = [](TaskHandle& task) {
        if (task)
        {
            mDAQmxStopTask(task);
            mDAQmxClearTask(task);
            task = nullptr;
        }
    };
    release(analog_taskHandle);
    for (auto& task : digital_taskHandle)
        release(task);
}

cNiDaq::~cNiDaq()
{
    stop_device();
}
