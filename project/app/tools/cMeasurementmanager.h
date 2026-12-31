/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include <wx/wx.h>
#include "cSingleton.h"
#include "cMeasurement.h"

class cDaqmx;
class cMeasurementControler;
class cMeasurement;

//class cMeasurementmanager :public cSingleton<cMeasurementmanager>
class cMeasurementmanager 
{
private:
	//friend class cSingleton<cMeasurementmanager>;

	std::shared_ptr<cMeasurementControler> m_meas_controler_;
	std::vector<std::shared_ptr<cMeasurement>> m_meas_pool;
	size_t signal_number = 0;
public:
	static cMeasurementmanager* getInstance();
	void set_measurement_controler(std::shared_ptr<cMeasurementControler> m_controler);
	void set_measurement(cMeasurement* measurement);
	/// Keep a registered legacy driver alive until acquisition has stopped.
	std::shared_ptr<cMeasurement> Retain(const cMeasurement* measurement) const;

	std::shared_ptr<cMeasurementControler> get_measurement_controler();
	std::vector<cMeasurement*> get_measurement_pool();
	size_t get_measurement_pool_size();
	cMeasurement* get_measurement(size_t position);
	MEAS_TYPE get_measurement_type(cMeasurement*);
	size_t get_measurement_channel_number(cMeasurement*);
	size_t get_measurement_total_channel_number(void);

	void destroy_measurement_pool();
	void start_all_devices();
	void stop_all_devices();
	/// Unregister and delete only the panel's driver, clearing its pointer.
	void DestroySubsystem(cMeasurement*& measurement);
};


