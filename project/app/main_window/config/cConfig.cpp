/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include "cConfig.h"
#include "DeviceComponents.h"
#include "cMeasurementmanager.h"
#include "cDaqmx.h"

//#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
//#define _SILENCE_ALL_CXX17_DEPRECATION_WARNINGS


#include <wx/dcbuffer.h>
#include <wx/combobox.h>
#include <wx/treectrl.h>
#include <wx/textctrl.h>

#include "cDevice.h"

#include "cTable.h"
#include "cPlot.h"

#include "cDeviceMonitor.h"
#include "cPressure.h"
#include "cVoltage.h"
#include "cVoltageRs.h"
#include "cOscope.h"
#include "c6510ui.h"

cConfig::cConfig(wxWindow* inst, std::shared_ptr <cDeviceMonitor> devmon, cSignalTable* signal_table, bool managed)
{
	std::cout << "cConfig ctor...\n"; 
	inst_ = inst; // wxFrame is the parent
	devmon_ = devmon;

	config_leftpanel_ = new wxPanel(inst, IDC_CONFIG_LEFT_PAN, wxDefaultPosition, inst->FromDIP(wxSize(300, 600)));
	config_leftpanel_->SetBackgroundColour(wxColor(220, 220, 225));

	config_rightpanel_ = new wxPanel(inst, IDC_CONFIG_RIGHT_PAN, wxDefaultPosition, inst->FromDIP(wxSize(600, 600)));
	//config_rightpanel_->SetBackgroundColour(wxColor(255, 55, 55)); // To not overlap on control border must be paint with same color gradiant as in DAQ or plugin
	//config_rightpanel_->Connect(wxEVT_PAINT, wxPaintEventHandler(cConfig::OnPaint)); // Draw gradiant grey

	/////////////////////////////////////////////////////////////
	//
	//	create a book to store each instrument panel
	//

	wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

	book = new wxSimplebook(config_rightpanel_, wxID_ANY);
	//book->SetEffectsTimeouts(1000, 1000);
	//book->SetEffect(wxSHOW_EFFECT_SLIDE_TO_RIGHT);
	book->SetFitToCurrentPage(true);


	/////////////////////////////////////////////////////////////
	//
	//	create new instrument as plugin here
	//

	// Both paths use the same editors, metadata and acquisition session.
	auto addPage = [this](DeviceDescriptor descriptor, wxPanel* panel, int access,
		DeviceRegistry::Capture capture, DeviceRegistry::LegacyDriver existing = {})
	{
		auto device = std::make_unique<cDevice>();
		device->set_access_type(access);
		device->set_device_name(descriptor.model);
		device->set_measurement_unit(descriptor.unit);
		PLUGIN_DATA page{};
		page.name = descriptor.page + L".dll";
		page.input_count = descriptor.inputs;
		page.outputcount = descriptor.outputs;
		page.tableSlots = descriptor.tableSlots;
		page.signal_count = descriptor.inputs + descriptor.outputs;
		page.panel = panel;
		page.device = device.get();
		builtinMetadata.push_back(std::move(device));
		plugin_vec.push_back(page);
		registry.Register(std::move(descriptor), std::move(capture), std::move(existing));
	};

	auto retain = [](cMeasurement* driver) {
		return cMeasurementmanager::getInstance()->Retain(driver);
	};
	auto fallback = [managed, retain](cMeasurement*& driver) -> DeviceRegistry::LegacyDriver {
		if (managed)
			return {};
		return [retain, &driver] { return retain(driver); };
	};

	m_daqmx = new cDaqmx(book, m_plot_, signal_table);
	m_daqmx->UseSession(managed);
	addPage(DeviceComponents::NiDaqmx(), m_daqmx->get_right_panel(), ALL,
		[this] { return DeviceComponents::CaptureDaq(*m_daqmx, *m_plot_, acquisitionHeader); },
		fallback(m_daqmx->m_daq_));

	m_pressure = new cPressure(book, devmon_, signal_table);
	addPage({"PACE6000", L"Pace 6000", "Bar", 1, 1}, m_pressure->get_right_panel(), ALL,
		[this] {
			m_pressure->save_current_device_config(0);
			return *m_pressure->GetPressureConfigStruct();
		}, [this, retain] { return retain(m_pressure->m_pressure_); });

	m_voltage = new cVoltage(book, devmon_, signal_table);
	m_voltage->UseSession(managed);
	addPage(DeviceComponents::Keithley2280(), m_voltage->get_right_panel(), ALL,
		[this] { return DeviceComponents::CaptureSupply(*m_voltage); }, 
		fallback(m_voltage->m_voltage_));

	m_voltage_rs = new cVoltageRs(book, devmon_, signal_table);
	m_voltage_rs->UseSession(managed);
	addPage(DeviceComponents::Rs6005(), m_voltage_rs->get_right_panel(), ALL,
		[this] { return DeviceComponents::CaptureSupply(*m_voltage_rs); }, fallback(m_voltage_rs->m_voltage_));

	m_oscope = new cOscope(book, devmon_, signal_table);
	addPage({"DSOX1202G", L"DSOX1202G", "Volt", 1, 1}, m_oscope->get_right_panel(), READ,
		[this] {
			m_oscope->save_current_device_config(0);
			return m_oscope->GetOscopeConfigStruct();
		}, [this, retain] { return retain(m_oscope->SelectedDriver()); });

	m_6510ui = new c6510ui(book, devmon_, signal_table);
	addPage({"DAQ6510", L"DAQ6510", "Volt", 1, 1}, m_6510ui->get_right_panel(), READ,
		[this] {
			m_6510ui->save_current_device_config(0);
			return m_6510ui->GetDaq6510ConfigStruct();
		}, [this, retain] { return retain(m_6510ui->SelectedDriver()); });

	cObjectmanager* manager = manager->getInstance();// Singleton...bad
	manager->set_daqmx(m_daqmx); // Singleton saver...bad
	manager->set_pressuredevice(m_pressure); // Singleton saver...bad
	manager->set_voltagedevice(m_voltage); // Singleton saver...bad
	manager->set_voltagersdevice(m_voltage_rs); // Singleton saver...bad
	manager->set_oscopedevice(m_oscope); // Singleton saver...bad
	manager->set_daq6510device(m_6510ui); // Singleton saver...bad

	/////////////////////////////////////////////////////
	// load and add dll instrument to plugin vec
	wchar_t lpszDir[MAX_PATH] = L"";
	DWORD dwLength = GetCurrentDirectory(MAX_PATH, lpszDir);
	std::wstring wDir;
	wDir.append(lpszDir);
	wDir.append(L"\\ADDON");
	std::wcout << "[*] Try to load plugin in folder: " << wDir << "\n";
	load_plugins(book, wDir);

	mainSizer->Add(book, 1, wxEXPAND);
	config_rightpanel_->SetSizer(mainSizer);

	/////////////////////////////////////////////////////
	// On top left choose framing mode acquisition
	// single shot or buffer shot
	// 
	//

	wxSizer* v_frame = new wxBoxSizer(wxVERTICAL);
	wxSizer* h_frame = new wxBoxSizer(wxHORIZONTAL);
	v_frame->Add(h_frame);

	wxArrayString frameSizeList;
	frameSizeList.push_back("1");
	frameSizeList.push_back("4096");

	wxComboBox* frame_size = new wxComboBox(config_leftpanel_, IDC_FRAME_SIZE, frameSizeList[0], wxDefaultPosition, inst->FromDIP(wxDefaultSize), frameSizeList, wxCB_READONLY | wxSUNKEN_BORDER | wxBG_STYLE_TRANSPARENT, wxDefaultValidator, _T(""));
	config_leftpanel_->Bind(wxEVT_COMBOBOX, &cConfig::OnFrameSizeSelected, this, IDC_FRAME_SIZE);

	h_frame->Add(new wxStaticText(config_leftpanel_, wxID_ANY, "Data frame size"), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
	h_frame->Add(frame_size, 1, wxEXPAND | wxALL, 5);


	/////////////////////////////////////////////////////
	// Populate tree ctrl with 
	// loaded plugin
	//

	wxImageList image_list;  
	config_tree_ctrl = new wxTreeCtrl(config_leftpanel_, IDCCONFIGTREE, wxDefaultPosition, inst->FromDIP(wxSize(300, 600)), wxBORDER_DOUBLE);
	config_tree_ctrl->Bind(wxEVT_LEFT_DOWN, &cConfig::OnClickdrop, this, IDCCONFIGTREE);
	config_tree_ctrl->SetBackgroundColour(wxColor(210, 210, 212));

	wxTreeItemId config_root = config_tree_ctrl->AddRoot(L"Plugins");
	wxTreeItemId config_voltage_node = config_tree_ctrl->AppendItem(config_root, "Measurement modules");

	// Remove ".dll" in filename and add it to the tree
	for (auto& plugin : plugin_vec)
	{
		plugin.name.resize(plugin.name.size() - 4); // suppress .dll from name
		config_tree_ctrl->AppendItem(config_voltage_node, plugin.name);
		std::wcout << "[*] Add to tree list view: " << plugin.name << "\n";
	}

	config_tree_ctrl->ExpandAll();

	wxBoxSizer* config_vtree_sizer_ = new wxBoxSizer(wxVERTICAL);
	config_vtree_sizer_->Add(v_frame, 0, wxEXPAND | wxALL, 5);
	config_vtree_sizer_->Add(config_tree_ctrl, 1, wxALL);
	config_leftpanel_->SetSizerAndFit(config_vtree_sizer_);

	 /////////////////////////////////////////////////////
	 // Add Dll plugin to the book
	 // 
	 //
	for (auto&& plugin : plugin_vec)
	{
		book->AddPage(plugin.panel, plugin.name.c_str());
		//plugin.panel->Connect(wxEVT_PAINT, wxPaintEventHandler(cConfig::OnPaint)); // Draw gradiant grey
	}

	config_hsizer_ = new wxBoxSizer(wxHORIZONTAL);
	config_hsizer_->Add(config_leftpanel_, 0, wxEXPAND);
	config_hsizer_->Add(config_rightpanel_, 1, wxEXPAND);

	book->SetSelection(0);

	config_hsizer_->Show(false);
}

cConfig::~cConfig()
{
	std::cout << "cConfig dtor...\n";
	unload_plugins(); 
	if (m_daqmx) { delete m_daqmx; 	m_daqmx = nullptr;}
	delete m_pressure;
	delete m_oscope;
	delete m_6510ui;
	delete m_voltage;
	delete m_voltage_rs;

	m_pressure = nullptr;
	m_voltage = nullptr;
	m_voltage_rs = nullptr;
}

DriverList cConfig::PrepareAcquisition()
{
	acquisitionHeader.clear();
	return registry.Prepare();
}

void cConfig::LockAcquisition(bool locked)
{
	config_leftpanel_->Enable(!locked);
	config_rightpanel_->Enable(!locked);
}

void cConfig::setFrameSize(size_t size)
{
	frame_size = size;
}

size_t cConfig::getFrameSize()
{
	return frame_size;
}

void cConfig::unload_plugins()
{
	for (auto& plugin : plugin_vec)
	{
		if (plugin.hInst != nullptr)
		{
			plugin.Dettach();
			//FreeLibrary(plugin.hInst);// Error occured when wxWidget use the garbage collector after
			plugin.hInst = nullptr;
		}
	}
}

void cConfig::load_plugins(wxWindow* parent, std::wstring folder_path)
{
	WIN32_FIND_DATA ffd;
	LARGE_INTEGER filesize;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	DWORD dwError = 0;

	// Find the first file in the directory.
	std::wstring searchpath = folder_path;
	searchpath.append(L"\\*");
	hFind = FindFirstFile(searchpath.c_str(), &ffd);

	if (INVALID_HANDLE_VALUE == hFind)
	{

	}

	// List all the files in the directory with some info about them.
	do
	{
		if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			//_tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
		}
		else
		{
			filesize.LowPart = ffd.nFileSizeLow;
			filesize.HighPart = ffd.nFileSizeHigh;
			//_tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);

			//std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
			std::wstring dllfilepath = folder_path;
			dllfilepath.append(L"\\");
			dllfilepath.append(ffd.cFileName);

			HINSTANCE hModule = nullptr;
			//std::cout << "[*] Found plugin module to load: " << dllfilepath << "\n";
			hModule = LoadLibrary(dllfilepath.c_str());
			if (hModule)
			{
				std::cout << "[*] Loading...\n";
				Attach = nullptr;
				Attach = (PLUGIN_ATTACH)GetProcAddress(hModule, "PLUGIN_Attach");
				if (!Attach)
				{
					std::cout << "[!] Failed to load function Attach() with GetProcAddress(). \n";
					FreeLibrary(hModule);
					continue;
					//break;
				}
				Dettach = nullptr;
				Dettach = (PLUGIN_DETTACH)GetProcAddress(hModule, "PLUGIN_Dettach");
				if (!Dettach)
				{
					std::cout << "[!] Failed to load function Dettach() with GetProcAddress(). \n";
					FreeLibrary(hModule);
					continue;
				}
				PStart = nullptr;
				PStart = (PLUGIN_START)GetProcAddress(hModule, "PLUGIN_Start");
				if (!PStart)
				{
					std::cout << "[!] Failed to load function PStart() with GetProcAddress(). \n";
					FreeLibrary(hModule);
					continue;
				}
				PStop = nullptr;
				PStop = (PLUGIN_STOP)GetProcAddress(hModule, "PLUGIN_Stop");
				if (!PStop)
				{
					std::cout << "[!] Failed to load function PStop() with GetProcAddress(). \n";
					FreeLibrary(hModule);
					continue;
				}
				std::wcout << "[*] Found plugin module to load: " << dllfilepath << "\n";
				std::wcout << "[*] Loading success. \n";		

				// Populate vector of PLUGIN_DATA
				std::wstring plugin_name = ffd.cFileName;

				// Attach the plugin DLL to the core system here
				cDevice* dev = nullptr;
				dev = Attach(parent);
				assert(dev != nullptr);

				wxPanel* plugin_panel = nullptr;
				if (dev != nullptr)
				{
					plugin_panel = dev->panel;
				}
				
				// If new device is a writer: 
				// add a new column in cTable with expected name and unit
				// 0 == READ
				// 1 == WRITE
				// 2 == ALL

				PLUGIN_DATA plugin_data;
				plugin_data.name = plugin_name;
				plugin_data.input_count = dev->get_input_number();
				plugin_data.outputcount = dev->get_output_number();
				plugin_data.signal_count = plugin_data.input_count + plugin_data.outputcount;
				plugin_data.panel = plugin_panel;
				plugin_data.device = dev;
				plugin_data.hInst = hModule;
				plugin_data.Attach = Attach;
				plugin_data.Dettach = Dettach;
				plugin_data.PStart = PStart;
				plugin_data.PStop = PStop;
				plugin_vec.push_back(plugin_data); // Add struct
			}
			else
			{
				dwError = GetLastError();
				std::cout << "[!] LoadLibrary() failed with code: 0x" << dwError << "\n";
			}
			//dwError = GetLastError();
		}
	} while (FindNextFile(hFind, &ffd) != 0);

	dwError = GetLastError();
	if (dwError != ERROR_NO_MORE_FILES)
	{

	}
	FindClose(hFind);
	return;	// return vector of wide string
}

wxPanel* cConfig::Getleftpan()
{
	return config_leftpanel_;
}

wxPanel* cConfig::Getrightpan()
{
	return config_rightpanel_;
}

wxBoxSizer* cConfig::Get_hsizer()
{
	return config_hsizer_;
}


cDaqmx* cConfig::get_nidaq()
{
	return m_daqmx;
}

std::vector<std::string> cConfig::OutputColumns() const
{
	std::vector<std::string> columns;
	for (const auto& page : plugin_vec)
	{
		if (!page.device)
			continue;
		const size_t slots = page.tableSlots ? page.tableSlots : page.outputcount;
		for (size_t index = 0; index < slots; ++index)
			columns.push_back(std::format("{}_{}({})", page.device->get_device_name(), index,
				page.device->get_measurement_unit()));
	}
	return columns;
}

std::vector<cDevice*> cConfig::get_device_vec()
{
	std::vector<cDevice*> vec;
	for (auto& plugin : plugin_vec)
	{
		if (plugin.device)
			vec.push_back(plugin.device);
	}
	return vec;
}

std::vector<std::string> cConfig::get_plugin_name_vec()
{
	std::vector<std::string> vec;
	for (auto& plugin : plugin_vec)
	{
		if (plugin.device)
			vec.push_back(plugin.device->get_device_name());
	}
	return vec;
}

std::vector<std::string> cConfig::get_plugin_unit_vec()
{
	std::vector<std::string> vec;
	for (auto& plugin : plugin_vec)
	{
		if(plugin.outputcount>0)
			vec.push_back(plugin.device->get_measurement_unit());
	}
	return vec;
}

std::vector<size_t> cConfig::get_plugin_output_number()
{
	std::vector<size_t> vec;
	for (auto& plugin : plugin_vec)
	{
			vec.push_back(plugin.outputcount);
	}
	return vec;
}

cPressure* cConfig::get_pressuredevice()
{
	return m_pressure;
}

cVoltage* cConfig::get_voltagedevice()
{
	return m_voltage;
}

cOscope* cConfig::get_oscopedevice()
{
	return m_oscope;
}

c6510ui* cConfig::get_daq6510device()
{
	return m_6510ui;
}

void cConfig::set_graph(cPlot* m_plot)
{
	m_plot_ = m_plot;
}

void cConfig::set_table(cTable* m_table)
{
	// Save cTable to add or remove colomn afterward
	m_table_ = m_table;
	m_daqmx->set_table(m_table_);
	m_pressure->set_table(m_table_);
	m_voltage->set_table(m_table_);
	m_voltage_rs->set_table(m_table_);
	m_oscope->set_table(m_table_);
	m_6510ui->set_table(m_table_);
}


void cConfig::OnClickdrop(wxMouseEvent& evt)
{

	wxPoint mouse_position = evt.GetPosition();
	int temp_num = wxTREE_HITTEST_ONITEMLABEL;

	wxTreeItemId id = nullptr;
	id = config_tree_ctrl->HitTest(mouse_position, temp_num);
	if (id == nullptr) // sanity check -> id
	{
		evt.Skip();
		return;
	}

	// If id exist handle panels
	if (id && config_tree_ctrl->ItemHasChildren(id))
	{

		// Root tree

	}
	else
	{
		// Children
		int index = 0;
		for (auto&& plug : plugin_vec)
		{
			// Compare with item(id) name and if match load the right panel
			wxString str = config_tree_ctrl->GetItemText(id);

			if (plug.name.compare(str) == 0)
			{

				// Hide all
				for (auto&& p : plugin_vec)
				{
					p.panel->Show(false);
				}

				// Show selected panel
				plug.panel->Show(true); // TODO maybe to delete as book->SetSelection already do the job just after

				// Show book page
				book->SetSelection(index);

				inst_->Layout();
			}
			index++;
		}
	}
	evt.Skip();
}

void cConfig::StopTest(bool stop)
{
	// Send click on STOP btn
	wxCommandEvent evt = wxCommandEvent(wxEVT_COMMAND_BUTTON_CLICKED, IDC_STARTBTN);
	wxPostEvent(inst_, evt);
}

void cConfig::OnPaint(wxPaintEvent& event)
{
	wxBufferedPaintDC dc(this, wxBUFFER_CLIENT_AREA);


	wxRect size = this->GetRect();

	size.x = 0;
	//dc.GradientFillLinear(size, wxColor(105, 105, 105), wxColor(255, 255, 255), wxUP);

	// change the brush to fill the whole client rectangle
	wxBrushList my_brush_list;
	wxBrush* my_brush = my_brush_list.FindOrCreateBrush(wxColour(255, 20, 20), wxBRUSHSTYLE_SOLID);
	dc.SetBrush(*my_brush); // custom filling
	dc.DrawRectangle(size);

	event.Skip();
}

void cConfig::OnFrameSizeSelected(wxCommandEvent& event)
{
    wxComboBox* combo = dynamic_cast<wxComboBox*>(event.GetEventObject());
    if (combo)
    {
        // Get the selected string
        wxString selectedText = combo->GetStringSelection();
        
        // get the index 
        int selectedIndex = combo->GetSelection();
        
        // convert to a number (frame_size)
        int value;
        if (selectedText.ToInt(&value))
        {
            setFrameSize(static_cast<size_t>(value));
        }
    }
}


