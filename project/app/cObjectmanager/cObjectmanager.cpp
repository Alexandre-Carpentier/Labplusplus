#include "cObjectmanager.h"
#include "cMeasurementControler.h"
#include "cCycleControler.h"
#include "cFooter.h"
#include <iostream>
#include <Windows.h>

// Meyers singleton - thread-safe since C++11
cObjectmanager* cObjectmanager::getInstance()
{
    static cObjectmanager instance;
    return &instance;
}

void cObjectmanager::kill()
{
    std::cout << "[*] cObjectmanager::kill()\n";

    if (m_footer_)
        m_footer_->StopAcquisition();

    // The frame owns the status bar.
    statusBar_ = nullptr;

    // [*] Delete owned objects AFTER stopping threads
    if (m_footer_)
    {
        std::cout << "  - deleting m_footer_\n";
        delete m_footer_;
        m_footer_ = nullptr;
    }

    if (m_plot_)
    {
        std::cout << "  - deleting m_plot_\n";
        // [!] Uncomment when ready: delete m_plot_;
        // m_plot_ = nullptr;
    }

    if (m_table_)
    {
        std::cout << "  - deleting m_table_\n";
        // [!] Uncomment when ready: delete m_table_;
        // m_table_ = nullptr;
    }

    if (m_config_)
    {
        std::cout << "  - deleting m_config_\n";
        // [!] Uncomment when ready: delete m_config_;
        // m_config_ = nullptr;
    }

    // cConfig owns the DAQ panel, which releases its own driver.
    m_daq_ = nullptr;
}
