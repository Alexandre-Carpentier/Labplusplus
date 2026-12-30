#include "../app/cycles_controler/cCycle.h"
#include "../app/measurements/physical_types/pressure/PressureReading.h"
#include "../app/tools/LaunchDevices.h"
#include <random>
#include <stdexcept>

struct Device
{
    int id;
    std::vector<int>& events;
    int launch_device()
    {
        events.push_back(id);
        if (id == 4)
            throw std::runtime_error("Simulated launch failure");
        return id == 2 ? -1 : 0;
    }
    void stop_device() { events.push_back(-id); }
};

int main()
{
    std::vector<int> events;
    Device first{1, events}, failed{2, events}, last{3, events}, throws{4, events};
    if (LaunchDevices<Device>({&first, &failed, &last}) || events != std::vector<int>{1, 2, -2, -1})
        return 1;
    events.clear();
    if (LaunchDevices<Device>({&first, &throws}) || events != std::vector<int>{1, 4, -4, -1})
        return 2;
    events.clear();
    if (!LaunchDevices<Device>({&first, &last}) || events != std::vector<int>{1, 3})
        return 3;

    for (auto response : {L"", L"OK", L":SENS:PRES", L":SENS:PRES 2.0bad",
                          L":SENS:PRES nan", L":SENS:PRES -2", L":SENS:PRES 21"})
        if (!std::isnan(ParsePressure(response)))
            return 4;
    if (ParsePressure(L":SENS:PRES 0\r\n") != 0 || ParsePressure(L":SENS:PRES -2.5e-1\r") != -0.25)
        return 5;

    cCycle cycle;
    STEPSTRUCT step{};
    step.duration = 0.5;
    step.jumpto = 1;
    step.jumpcount = 1;
    cycle.set_step_table({step});
    if (cycle.EstimatedDuration() != 1 || cycle.next() != cCycle::StepResult::Jumped
        || cycle.next() != cCycle::StepResult::Completed)
        return 6;

    // Compare the estimate against the real transition logic for mixed jump paths.
    std::mt19937 random(17);
    for (int test = 0; test < 500; ++test)
    {
        std::vector<STEPSTRUCT> steps(1 + random() % 8);
        for (auto& row : steps)
        {
            row.duration = 0.25 * (1 + random() % 12);
            row.jumpto = static_cast<int>(1 + random() % steps.size());
            row.jumpcount = random() % 5;
        }
        cycle.set_current_step(0);
        cycle.set_step_table(steps);
        cycle.set_total_step_number(static_cast<int>(steps.size()) - 1);
        cycle.set_total_loop_number(test % 4);
        const auto estimate = cycle.EstimatedDuration();
        double actual = 0;
        do
        {
            actual += cycle.get_duration();
        } while (cycle.next() != cCycle::StepResult::Completed);
        if (estimate != actual * (1 + test % 4))
            return 7;
    }
    return 0;
}
