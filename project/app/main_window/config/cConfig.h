/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include <wx/wx.h>
#include <wx/simplebook.h>
#include "AcquisitionSession.h"

class cSignalTable;
class cTable;
class cPlot;
class cDaqmx;
class cDevice;
class cPressure;
class cVoltage;
class cVoltageRs;
class cOscope;
class cDeviceMonitor;
class c6510ui;

class cConfig : public wxFrame
{
private:
	wxWindow* inst_;
	size_t frame_size = 1;
	wxPanel* config_leftpanel_ = nullptr;
	wxPanel* config_rightpanel_ = nullptr;
	wxBoxSizer* config_hsizer_ = nullptr;

	wxSimplebook* book = nullptr;

	wxBoxSizer* config_panel_sizer = nullptr;
	wxPanel* config_panel = nullptr;

	std::shared_ptr <cDeviceMonitor> devmon_ = nullptr;
	cTable* m_table_ = nullptr;
	cPlot* m_plot_ = nullptr;
	cDaqmx* m_daqmx = nullptr;
	DeviceRegistry registry;
	std::vector<std::unique_ptr<cDevice>> builtinMetadata;
	std::string acquisitionHeader;
	cPressure* m_pressure = nullptr;
	cVoltage* m_voltage = nullptr;
	cVoltageRs* m_voltage_rs = nullptr;
	cOscope* m_oscope = nullptr;
	c6510ui* m_6510ui = nullptr;

	typedef cDevice* (*PLUGIN_ATTACH)(wxWindow*);
	PLUGIN_ATTACH Attach = nullptr;
	typedef bool (*PLUGIN_DETTACH)();
	PLUGIN_DETTACH Dettach = nullptr;
	typedef bool (*PLUGIN_START)();
	PLUGIN_START PStart = nullptr;
	typedef bool (*PLUGIN_STOP)();
	PLUGIN_START PStop = nullptr;

	struct PLUGIN_DATA
	{
		std::wstring name = L"";
		wxPanel* panel = nullptr;
		cDevice* device;
		HINSTANCE hInst = nullptr;
		// Fct ptr
		PLUGIN_ATTACH Attach = nullptr;
		PLUGIN_DETTACH Dettach = nullptr;
		PLUGIN_START PStart = nullptr;
		PLUGIN_STOP PStop = nullptr;
		// Signal configuration
		size_t input_count;
		size_t outputcount;
		size_t tableSlots = 0;
		size_t signal_count;
		short uniqueID;
	};
	std::vector<PLUGIN_DATA> plugin_vec;

public:
	cConfig(wxWindow* inst, std::shared_ptr <cDeviceMonitor> devmon, cSignalTable* signal_table, bool managed = true);
	~cConfig();
	/// Collect enabled built-ins in graph order, including legacy selections.
	DriverList PrepareAcquisition();
	/// Return the instrument serial numbers for the prepared session.
	const std::string& AcquisitionHeader() const { return acquisitionHeader; }
	/// Freeze configuration pages during acquisition without changing individual control states.
	void LockAcquisition(bool locked);
	void setFrameSize(size_t size);
	size_t getFrameSize();
	void OnClickdrop(wxMouseEvent& evt);
	void StopTest(bool stop);
	void unload_plugins();
	void load_plugins(wxWindow* parent, std::wstring folder_path);
	wxPanel* Getleftpan();
	wxPanel* Getrightpan();
	wxBoxSizer* Get_hsizer();

	// Plugin and device access here
	cPressure* get_pressuredevice();
	cVoltage* get_voltagedevice();
	cOscope* get_oscopedevice();
	c6510ui* get_daq6510device();
	cDaqmx* get_nidaq();

	/// Build cycle column labels from the same model metadata as the configuration pages.
	std::vector<std::string> OutputColumns() const;
	std::vector<cDevice*> get_device_vec();
	std::vector<std::string> get_plugin_name_vec();
	std::vector<std::string> get_plugin_unit_vec();
	std::vector<size_t> get_plugin_output_number();

	void set_graph(cPlot* m_plot);
	void set_table(cTable* m_table);
	void OnPaint(wxPaintEvent& event);
	void OnFrameSizeSelected(wxCommandEvent& event);
};



