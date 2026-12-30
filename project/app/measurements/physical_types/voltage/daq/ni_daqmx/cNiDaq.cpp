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

cNiDaq::cNiDaq()
{
    std::cout << "cNiDaq ctor...\n";
    analog_taskHandle = nullptr;
    digital_taskHandle;
    ZeroMemory(digital_taskHandle, MAX_CHAN);

    result.buffer;
    result.buffer_size = 0;
    DAQret = 0;
};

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
    assert(config_struct->channel_enabled.size() <= 48);
    assert(config_struct->channel_index <= 48);
    assert(config_struct->chan_number <= 48);

    config_struct_ = *config_struct;
}

int cNiDaq::launch_device()
{
    std::cout << "[*] cNiDaq->launching...\n";
    if (config_struct_.device_name.size() == 0)
    {
        std::cout << "[!] launch_device() failed. Error configuration structure empty...\n";
        return -1;
    }

        // Setup DAQmx

    if (0 != mDAQmxSelfTestDevice(config_struct_.device_name))
    {
        MessageBox(0, 0, L"DAQmxSelfTestDevice Failed", 0);
    }

        // Check compatible measurement

    int32 meas_types[29] = { 0 }; // officially 29 different type is supported by NI
    if (0 != mDAQmxGetDevAISupportedMeasTypes(config_struct_.device_name, meas_types, _countof(meas_types)))
    {
        // DAQmx_Val_Voltage 	    10322 	Voltage measurement.
        // DAQmx_Val_Temp_TC 	    10303 	Temperature measurement using a thermocouple.
        // DAQmx_Val_Temp_Thrmstr   10302 	Temperature measurement using a thermistor.     
        bool bvolt = false; bool btc = false; bool bthm = false;

        for (auto& meastype : meas_types)
        {
            if (meastype == DAQmx_Val_Voltage)
                bvolt = true;

            if (meastype == DAQmx_Val_Temp_TC)
                btc = true;

            if (meastype == DAQmx_Val_Temp_Thrmstr)
                bthm = true;
        }

        if (!(bvolt == true && btc == true && bthm == true))
        {
            MessageBox(0, L"Be carefull your DAQ system desn't support Voltage,Thermocouple and Thermistor measurements.", L"DAQmxGetDevAISupportedMeasTypes Warnings", 0);
        }
    }

    char producttype[256] = "";
    mDAQmxGetDevProductType(config_struct_.device_name, producttype, sizeof(producttype)); // Indicates the product name of the device.

    char modulenames[256] = "";
    mDAQmxGetDevChassisModuleDevNames(config_struct_.device_name, modulenames, sizeof(modulenames));

    int analog_count = 0;
    DAQret = mDAQmxCreateTask("", &analog_taskHandle);
    if (0 != DAQret)
    {
        MessageBox(0, 0, L"DAQmxCreateTask for analog channels Failed", 0);
    }

    int digital_count = 0;


    for (int c = 0; c < config_struct_.chan_number; c++)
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
                //char* Cscalename = NULL;
                int DAQ_customscale = DAQmx_Val_Volts;
                if (config_struct_.channel_linearize[c].compare("No") != 0)
                {
                    DAQ_customscale = DAQmx_Val_Volts;

                    std::string scale_name = config_struct_.channel_linearize[c].ToStdString();
                    //Cscalename = new char[scale_name.length() + 1];
                    //strcpy(Cscalename, scale_name.c_str());

                    double scale_slope = 0.0;
                    config_struct_.channel_linearize_slope[c].ToCDouble(&scale_slope);
                    double scale_intercept = 0.0;
                    config_struct_.channel_linearize_shift[c].ToCDouble(&scale_intercept);
                    /*
                    DAQret = DAQmxCreateLinScale(scale_name.c_str(), scale_slope, scale_intercept, DAQmx_Val_Volts, config_struct_.channel_linearize_unit[c].c_str());
                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateLinScale Failed", 0);
                    }
                    */
                }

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

                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIVoltageChan() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return 0;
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
                    std::cout << "[!] TC chan: " << chan.c_str() << "name " << name.c_str() << "AnalogHandle" << analog_taskHandle << "\n";
                    DAQret = mDAQmxCreateAIThrmcplChan(
                        analog_taskHandle,
                        chan.c_str(),           // DEV1/ai0
                        name.c_str(),           // Chan0
                        -100.0,                 // -100°C min
                        200.0,                  // 200°C max
                        DAQmx_Val_DegC,         // We are European °C
                        DAQmx_Val_T_Type_TC,    // TODO: add different type in the panel
                        DAQmx_Val_BuiltIn,      // Built in cold junction measurement because it is easier
                        0,                      // not used
                        ""                      // not used
                    );

                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIThrmcplChan() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return 0;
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

                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateAIThrmstrChanIex() Failed", 0);
                        mDAQmxClearTask(analog_taskHandle);
                        analog_taskHandle = nullptr;
                        return 0;
                    }

                }
            }
            else if (config_struct_.channel_mode.at(c) == CHANDIGITAL)
            {
                DAQret = mDAQmxCreateTask("", &digital_taskHandle[c]);
                if (0 != DAQret)
                {
                    MessageBox(0, 0, L"DAQmxCreateTask for digital channels Failed", 0);
                }

                digital_count++;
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

                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateDIChan() Failed", 0);
                        mDAQmxClearTask(digital_taskHandle[c]);
                        digital_taskHandle[c] = nullptr;
                        return 0;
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

                    if (0 != DAQret)
                    {
                        MessageBox(0, 0, L"DAQmxCreateDOChan() Failed", 0);
                        mDAQmxClearTask(digital_taskHandle[c]);
                        digital_taskHandle[c] = nullptr;
                        return 0;
                    }
                }
            }
        }
    }

    if (analog_count > 0)
    {
        DAQret = mDAQmxStartTask(analog_taskHandle);
        if (0 != DAQret)
        {
            MessageBox(0, 0, L"DAQmxStartTask Failed", 0);
            mDAQmxStopTask(analog_taskHandle);
            mDAQmxClearTask(analog_taskHandle);
            analog_taskHandle = nullptr;
        }
    }
    else { mDAQmxClearTask(analog_taskHandle); analog_taskHandle = nullptr; }

    if (digital_count > 0)
    {
        for (auto& task : digital_taskHandle)
        {
            DAQret = mDAQmxStartTask(task);
            if (0 != DAQret)
            {
                mDAQmxStopTask(task);
                mDAQmxClearTask(task);
                std::cout << "[*] DAQmxStopTask() in Usb6001.cpp\n";
                std::cout << "[*] DAQmxClearTask() in Usb6001.cpp\n";
                task = nullptr;
            }
        }
    }
    else 
    {
        for (auto& task : digital_taskHandle)
        {
                mDAQmxStopTask(task);
                mDAQmxClearTask(task);
                std::cout << "[*] No digital input clearing the task\n";
                task = nullptr;
        }
    }

    size_t nb_sig = chan_count();
    std::cout << "[*] result.buffer_size set to " << nb_sig << " in Usb6001.cpp\n";
    result.buffer_size = nb_sig;

    std::cout << "[*] DAQmxStartTask() in Usb6001.cpp\n";

    return 0;
}

DATAS cNiDaq::read()
{ 
    int32 chan_type = 0;
    char buff[512]=""; 
    double timeout_s = 2.0;

    int position = 0;
    size_t AIO_number = 0;
    size_t AI_number = 0;
    size_t AO_number = 0;

    size_t DIO_number = 0;
    size_t DI_number = 0;
    size_t DO_number = 0;

    std::vector<uInt8> results;

    for (auto type : config_struct_.channel_mode)
    {
        if (type == CHANANALOG)
        {
            if (config_struct_.channel_enabled.at(position))
            {
                if (config_struct_.channel_permision.at(position) == CHANREAD)
                {
                    AI_number++;
                }
                else
                {
                    AO_number++;
                }
                AIO_number++;
            }      
        }
        if (type == CHANDIGITAL)
        {
            if (config_struct_.channel_enabled.at(position))
            {
                if (config_struct_.channel_permision.at(position) == CHANWRITE)
                {
                    DO_number++;
                }
                else
                {
                    DI_number++;
                }
                DIO_number++;
            }
        }         
        position++;
    }

    if (AIO_number > 0)
    {
        //DAQmxGetTaskName(taskHandle, buff, 256);// "_unnamedTask<0>"

        
        DAQret = mDAQmxGetTaskChannels(analog_taskHandle, buff, 512);// "Digital0" 

        // Tokenize buff
        std::vector<std::string> channel_task_name;
        std::string string_task = buff; 
        string_task.append(",");
        size_t pos = string_task.find(",");
        while (pos != std::string::npos and pos>0)
        {
            if (pos > 0)
            {
                channel_task_name.push_back(string_task.substr(0, pos));            
            }
            string_task.erase(0, pos);
            pos = string_task.find(",");
        }
       
        /*
        strcat(buff, ",");
        const char* separator = ",";
        char* strToken = strtok(buff, separator);
        if (strToken != NULL)
        {
            std::string tok = strToken;
            channel_task_name.push_back(tok);
        }
        while (strToken != NULL) {
            printf("%s\n", strToken);
            strToken = strtok(NULL, separator);
            if (strToken != NULL)
            {
                std::string tok = strToken;
                channel_task_name.push_back(tok);
            }               
        }
        */

        assert(channel_task_name.size() > 0);
        for (auto& token : channel_task_name)
        {
            DAQret = mDAQmxGetAIMeasType(analog_taskHandle, token.c_str(), &chan_type);
        }

        //if (chan_type == DAQmx_Val_Voltage || chan_type == DAQmx_Val_Temp_TC || chan_type == DAQmx_Val_Temp_Thrmstr)
        //{

            int32 read_nb = 0;
            DAQret = mDAQmxReadAnalogF64(analog_taskHandle, sample_number, timeout_s, DAQmx_Val_GroupByChannel, multiple_data, result.buffer_size * sample_number, &read_nb, NULL); // Read multiple sample
            if (read_nb != sample_number)
            {
                std::cout << "[!] DAQmxReadAnalogF64() read issue in Usb6001.cpp\n";
            }

            if (0 != DAQret)
            {
                wxLogError("[!] DAQmxReadAnalogF64 failed (%d).", static_cast<int>(DAQret));
                mDAQmxClearTask(analog_taskHandle);
                //TODO: exit
            }

            // averaging
            for (int k = 0; k < AIO_number; k++)
            {
                result.buffer[k] = 0.0;
                for (int i = sample_number * k; i < sample_number * (k + 1); i++)
                {
                    result.buffer[k] += multiple_data[i];
                }
                result.buffer[k] = result.buffer[k] / sample_number;
            }

            // scaling
            for (int j = 0; j < AIO_number; j++)
            {
                double a = 0.0;
                double b = 0.0;
                config_struct_.channel_linearize_slope[j].ToCDouble(&a);
                config_struct_.channel_linearize_shift[j].ToCDouble(&b);
                result.buffer[j] = a * result.buffer[j] + b;
            }
        //}
    }
    if(DIO_number>0)
    {
        for (auto& task : digital_taskHandle)
        {
            if (task)
            {
                char digital_chan_names[512] = "";
                DAQret = mDAQmxGetTaskChannels(digital_taskHandle, digital_chan_names, 512);// "Digital0" 
                std::cout << "[*] Digital task channel: " << digital_chan_names << "\n";
            }
        }

        if (DI_number > 0)
        {
            uInt8 read_buffer[48];
            memset(read_buffer, 0, 48);
            int32 sample_read = 0;
            int32 bytes_per_samples = 0;

            // Digital input
            DAQret = mDAQmxReadDigitalLines(digital_taskHandle, 1, timeout_s, DAQmx_Val_GroupByChannel, read_buffer, DIO_number, &sample_read, &bytes_per_samples, NULL);
            if (DAQret != 0)
            {
                //MessageBox(0, L"Failed at DAQmxReadDigitalLines()", 0, 0);
            }

            for (int i = 0; i < sample_read; i++)
            {
                result.buffer[DI_number + i] = read_buffer[i];
            }
        }
        else if (DO_number > 0)
        {
            uInt8 read_buffer[1];

            
            size_t total_sample_read = 0;
            for (auto& task : digital_taskHandle)
            {
                if (task)
                {
                    int32 sample_read = 0;
                    int32 bytes_per_samples = 0;

                    uInt32 chan_number_in_task = 0;
                    mDAQmxGetTaskNumChans(task, &chan_number_in_task);
                    std::cout << "[*] Chan number: " << chan_number_in_task << "in current task.\n";

                    // Digital input
                    DAQret = mDAQmxReadDigitalLines(task, DAQmx_Val_Auto, timeout_s, DAQmx_Val_GroupByChannel, read_buffer, 1, &sample_read, &bytes_per_samples, NULL);
                    total_sample_read += sample_read;

                    results.push_back(read_buffer[0]);

                    if (DAQret != 0)
                    {
                        //MessageBox(0, L"Failed at DAQmxReadDigitalLines()", 0, 0);
                    }
                    chan_number_in_task++;
                }
            }
            
            for (int i = 0; i < total_sample_read; i++)
            {
                result.buffer[AIO_number + i] = static_cast<double>(results[i]); // concat after Analog input
            }
            
        }
    }
    return result;
}

CHUNKS cNiDaq::read_multiple()
{
    assert(analog_taskHandle);
    int32 chan_type = 0;
    char buff[512] = "";
    double timeout_s = 2.0;

    int position = 0;
    size_t AIO_number = 0;
    size_t AI_number = 0;
    size_t AO_number = 0;

    size_t DIO_number = 0;
    size_t DI_number = 0;
    size_t DO_number = 0;

    std::vector<uInt8> results;

    for (auto type : config_struct_.channel_mode)
    {
        if (type == CHANANALOG)
        {
            if (config_struct_.channel_enabled.at(position))
            {
                if (config_struct_.channel_permision.at(position) == CHANREAD)
                {
                    AI_number++;
                }
                else
                {
                    AO_number++;
                }
                AIO_number++;
            }
        }
        if (type == CHANDIGITAL)
        {
            if (config_struct_.channel_enabled.at(position))
            {
                if (config_struct_.channel_permision.at(position) == CHANWRITE)
                {
                    DO_number++;
                }
                else
                {
                    DI_number++;
                }
                DIO_number++;
            }
        }
        position++;
    }

    if (AIO_number > 0)
    {
        //DAQmxGetTaskName(taskHandle, buff, 256);// "_unnamedTask<0>"

        DAQret = mDAQmxGetTaskChannels(analog_taskHandle, buff, 512);// "Digital0" 

        // Tokenize buff
        std::vector<std::string> channel_task_name;
        std::string string_task = buff;
        string_task.append(",");
        size_t pos = string_task.find(",");
        while (pos != std::string::npos and pos > 0)
        {
            if (pos > 0)
            {
                channel_task_name.push_back(string_task.substr(0, pos));
            }
            string_task.erase(0, pos);
            pos = string_task.find(",");
        }

        assert(channel_task_name.size() > 0);
        for (auto& token : channel_task_name)
        {
            DAQret = mDAQmxGetAIMeasType(analog_taskHandle, token.c_str(), &chan_type);
        }

        int32 read_nb = 0;
        DAQret = mDAQmxReadAnalogF64(analog_taskHandle, sample_numbers, timeout_s, DAQmx_Val_GroupByChannel, multiple_data, 1 * sample_numbers, &read_nb, NULL); // Read multiple sample
        if (read_nb != sample_numbers)
        {
            std::cout << "[!] DAQmxReadAnalogF64() read issue in cNIDaq.cpp\n";
        }

        if (0 != DAQret)
        {
            if (DAQret == -200279)
            {
                std::print(" 	Onboard device memory overflow. Because of system and/or bus-bandwidth limitations, the driver could not read data from the device fast enough to keep up with the device throughput. Reduce your sample rate. If your data transfer method is interrupts, try using DMA or USB Bulk. You can also use a product with more onboard memory or reduce the number of programs your computer is executing concurrently. ");
            }
            if (DAQret == -200279)
            {
                std::print("The application is not able to keep up with the hardware acquisition. Increasing the buffer size, reading the data more frequently, or specifying a fixed number of samples to read instead of reading all available samples might correct the problem. \n");
            }
            wxLogError("[!] DAQmxReadAnalogF64 failed (%d).", static_cast<int>(DAQret));
        }
      
        // Nombre d'échantillons à copier (ne pas dépasser MAX_FRAME)
        size_t frames_to_copy = (sample_numbers < MAX_FRAME) ? static_cast<size_t>(sample_numbers) : MAX_FRAME;
        for (size_t i = 0; i < frames_to_copy; ++i)
        {
            arr[i] = static_cast<double>(multiple_data[i]);
        }
        // remplir le reste avec 0.0 si nécessaire
        for (size_t i = frames_to_copy; i < MAX_FRAME; ++i)
        {
            arr[i] = 0.0;
        }
        
        result_multiple.clear();
        result_multiple.push_back(arr);
    }
    if (DIO_number > 0)
    {
        for (auto& task : digital_taskHandle)
        {
            if (task)
            {
                char digital_chan_names[512] = "";
                DAQret = mDAQmxGetTaskChannels(digital_taskHandle, digital_chan_names, 512);// "Digital0" 
                std::cout << "[*] Digital task channel: " << digital_chan_names << "\n";
            }
        }

        if (DI_number > 0)
        {
            uInt8 read_buffer[48];
            memset(read_buffer, 0, 48);
            int32 sample_read = 0;
            int32 bytes_per_samples = 0;

            // Digital input
            DAQret = mDAQmxReadDigitalLines(digital_taskHandle, 1, timeout_s, DAQmx_Val_GroupByChannel, read_buffer, DIO_number, &sample_read, &bytes_per_samples, NULL);
            if (DAQret != 0)
            {
                //MessageBox(0, L"Failed at DAQmxReadDigitalLines()", 0, 0);
            }

            for (int i = 0; i < sample_read; i++)
            {
                result.buffer[DI_number + i] = read_buffer[i];
            }
        }
        else if (DO_number > 0)
        {
            uInt8 read_buffer[1];


            size_t total_sample_read = 0;
            for (auto& task : digital_taskHandle)
            {
                if (task)
                {
                    int32 sample_read = 0;
                    int32 bytes_per_samples = 0;

                    uInt32 chan_number_in_task = 0;
                    mDAQmxGetTaskNumChans(task, &chan_number_in_task);
                    std::cout << "[*] Chan number: " << chan_number_in_task << "in current task.\n";

                    // Digital input
                    DAQret = mDAQmxReadDigitalLines(task, DAQmx_Val_Auto, timeout_s, DAQmx_Val_GroupByChannel, read_buffer, 1, &sample_read, &bytes_per_samples, NULL);
                    total_sample_read += sample_read;

                    results.push_back(read_buffer[0]);

                    if (DAQret != 0)
                    {
                        //MessageBox(0, L"Failed at DAQmxReadDigitalLines()", 0, 0);
                    }
                    chan_number_in_task++;
                }
            }

            for (int i = 0; i < total_sample_read; i++)
            {
                //result_multiple.buffer[AIO_number + i] = static_cast<double>(results[i]); // concat after Analog input
            }

        }
    }
    return result_multiple;
}

void cNiDaq::set(double* value, size_t length)
{
    assert(length < MAX_CHAN);
    assert(value != nullptr);

    double timeout_s = 2.0;
    bool bAutostart = true;
    uInt8 write_buffer[MAX_CHAN];
    ZeroMemory(write_buffer, sizeof(write_buffer));
    int32 sample_written = 0;

    // populate write buffer 

    for (uInt8 i = 0; i < length; i ++)
    {
        std::cout << "[*] length: " << length << "\n";
        std::cout << "[*] double[0][1][2][3]: " << *value << " " << *(value + 1) << " " << *(value + 2) << " " << *(value + 3) << "\n";
        
        if (*(value + i) > 0.0)
        {
            write_buffer[i] = (uInt8)1;
        }     
        else
        {
            write_buffer[i] = (uInt8)0;
        }
    }

    // write

   // if (digital_taskHandle)
   // {
    //    DAQret = DAQmxWriteDigitalLines(digital_taskHandle, 2, bAutostart, timeout_s, DAQmx_Val_GroupByChannel, write_buffer, &sample_written, NULL);

    //    if (DAQret != 0)
     //   {
    //        std::cout << "[!] DAQ digital write failed\n";
    //    }
   // }

    uInt8 cmd[1];

    int i = 0;
    for (auto& task : digital_taskHandle)
    {
        if (task != nullptr)
        {
            if (*(value + i) > 0.0)
                cmd[0] = 1;
            else
                cmd[0] = 0;

            DAQret = mDAQmxWriteDigitalLines(task, 1, bAutostart, timeout_s, DAQmx_Val_GroupByChannel, cmd, &sample_written, NULL);
            if (DAQret != 0)
            {
                std::cout << "[!] DAQ digital write failed\n";
            }
            i++;
            std::cout << "\n";
        }    
    }
}

void cNiDaq::stop_device()
{
    std::cout << "cNiDaq->stoping...\n";
    if (analog_taskHandle != nullptr)
    {
        mDAQmxStopTask(analog_taskHandle);
        mDAQmxClearTask(analog_taskHandle);
        std::cout << "[*] DAQmxStopTask() in Usb6001.cpp\n";
        std::cout << "[*] DAQmxClearTask() in Usb6001.cpp\n";
        analog_taskHandle = nullptr;
    }
    //if (digital_taskHandle != nullptr)
    //{
    for (auto& task : digital_taskHandle)
    {
        if (task != nullptr)
        {
            mDAQmxStopTask(task);
            mDAQmxClearTask(task);
            std::cout << "[*] DAQmxStopTask() in Usb6001.cpp\n";
            std::cout << "[*] DAQmxClearTask() in Usb6001.cpp\n";
            task = nullptr;
        }
    }
    //}
}

cNiDaq::~cNiDaq()
{
    std::cout << "cNiDaq dtor...\n";
    if (analog_taskHandle != nullptr)
    {
        mDAQmxStopTask(analog_taskHandle);
        mDAQmxClearTask(analog_taskHandle);
        std::cout << "[*] DAQmxStopTask() in Usb6001.cpp\n";
        std::cout << "[*] DAQmxClearTask() in Usb6001.cpp\n";
        analog_taskHandle = nullptr;
    }
    for (auto& task : digital_taskHandle)
    {
        if (task != nullptr)
        {
            mDAQmxStopTask(task);
            mDAQmxClearTask(task);
            task = nullptr;
        }
    }
};


