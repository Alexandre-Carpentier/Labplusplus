/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once

class cInicfg
{
private:
	void load_table();

public:
	/// Load the persisted cycle columns when the grid is available.
	cInicfg();

	/// Save the active rows while the main window still owns the grid.
	void save_table();
};
