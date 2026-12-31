# Acquisition and legacy devices

NI-DAQmx, the Keithley 2280S and the RS6005P use session-managed drivers by default. The existing configuration pages, NI settings files, table columns and ADDON entry points remain available. Pressure, the oscilloscope and the DAQ6510 keep their address-created drivers.

## Choosing the compatibility path

Edit the LABPLUSPLUS_LEGACY_DEVICES define at the top of project/app/main_window/cMain.cpp and rebuild Lab++. The default value of 0 creates NI-DAQmx and DC supply drivers at Start. Set it to 1 to create them when selecting an address. Both modes use the same acquisition lifecycle.

## Lifecycle

1. On Start, the UI captures enabled devices in page order. NI-DAQmx commits the current channel, saves the existing INI format and passes a copy of the complete configuration to its driver. A DAQ with no active channels is skipped.
2. The registry creates drivers for the selected addresses. The Simulated selection uses the model's simulation factory. For legacy devices, the registry retains the driver already registered by the page.
3. The session launches its drivers in order. A failure stops the attempted drivers in reverse order. The graph and polling worker use the session's channel count and driver order.
4. Stop joins the measurement and cycle workers, flushes the graph and stops the drivers in reverse order. The session releases its references. Legacy panels keep their selected drivers until the selection changes.

The legacy measurement pool contains address-created drivers only. Use `AcquisitionSession::Devices()` for the devices participating in a run. Scalar instruments hold one reading across a buffered frame. This does not increase their sampling rate.

The cycle table uses the existing column names as persistence keys. NI digital output columns use the channel index, so the grid reserves hidden slots for all 48 channel positions even though the model advertises 16 outputs. This keeps a digital line at channel 32 addressable without renumbering earlier columns.

The legacy frame selector still chooses single or buffered polling. Buffered reads use the existing 512-sample `MAX_FRAME` blocks. The RS6005P serial backend retains its existing setpoint query and placeholder second value. Do not interpret that pair as independent current and voltage measurements.

## Verification

Build `labapp`, `sample_row_test`, `measurement_pool_test` and `acquisition_session_test` from the top-level CMake project. Run CTest in the build tree's `project/test` directory. The session test uses mock NI function pointers and simulated instruments. It does not open hardware.

For a UI check, run both modes with simulated addresses. Enable two nonadjacent NI channels, both supplies and the scope. Verify signal names and column order, start and stop a cycle, then disable one supply and repeat. Reopen the NI configuration to check persisted channel names, ranges, scaling, filter and serial numbers.
