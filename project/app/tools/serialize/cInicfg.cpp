/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#include <wx/wx.h>
#include <wx/fileconf.h>
#include "cInicfg.h"
#include "cObjectmanager.h"
#include "cTable.h"

namespace
{
	constexpr auto configFile = "Lab++TableConfig.ini";

	bool IsCycleColumn(const wxString& label)
	{
		return label == "Jump count (n)" || label == "Jump to (i)" || label == "Duration (s)";
	}
}

cInicfg::cInicfg()
{
	load_table();
}

void cInicfg::load_table()
{
	auto* table = cObjectmanager::getInstance()->get_table();
	if (!table || !table->grid)
		return;

	auto& grid = *table->grid;
	wxFileConfig cfg(wxEmptyString, wxEmptyString, configFile, wxEmptyString, wxCONFIG_USE_LOCAL_FILE, wxConvAuto());
	cfg.SetPath("/TABLE");
	for (int col = 0; col < grid.GetNumberCols(); ++col)
	{
		const auto label = grid.GetColLabelValue(col);
		if (!IsCycleColumn(label))
			continue;

		for (int row = 0; row < grid.GetNumberRows(); ++row)
		{
			wxString value;
			if (cfg.Read(label + wxString::Format("_%d", row), &value))
				grid.SetCellValue(row, col, value);
		}
	}
}

void cInicfg::save_table()
{
	auto* table = cObjectmanager::getInstance()->get_table();
	if (!table || !table->grid)
		return;

	auto& grid = *table->grid;
	const int lastRow = table->get_last_active_line();
	wxFileConfig cfg(wxEmptyString, wxEmptyString, configFile, wxEmptyString, wxCONFIG_USE_LOCAL_FILE, wxConvAuto());
	cfg.DeleteGroup("TABLE");
	cfg.SetPath("/TABLE");
	for (int col = 0; col < grid.GetNumberCols(); ++col)
	{
		const auto label = grid.GetColLabelValue(col);
		if (!IsCycleColumn(label))
			continue;

		for (int row = 0; row <= lastRow && row < grid.GetNumberRows(); ++row)
		{
			const auto value = grid.GetCellValue(row, col);
			if (!value.empty())
				cfg.Write(label + wxString::Format("_%d", row), value);
		}
	}
	if (!cfg.Flush())
		std::cerr << "[!] Failed to save the cycle table.\n";
}
