/////////////////////////////////////////////////////////////////////////////
// Author:      Alexandre CARPENTIER
// Modified by:
// Created:     01/01/23
// Copyright:   (c) Alexandre CARPENTIER
// Licence:     LGPL-2.1-or-later
/////////////////////////////////////////////////////////////////////////////

#include "cCycle.h"
#include <algorithm>
#include <limits>

	cCycle::cCycle()
	{
		std::cout << "cCycle ctor...\n";
		cycle = std::make_shared<CYCLESTRUCT>();
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->current_step = 0;
		cycle->total_step = 0;
		cycle->current_loop = 0;
		cycle->total_loop = 0;
	}

	cCycle::~cCycle()
	{
		std::cout << "cCycle dtor...\n";
	}

	// clear old cycles 
	void cCycle::clear_cycles()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->current_step = 0;
		cycle->total_step = 0;
		cycle->current_loop = 0;
		cycle->total_loop = 0;
		for (size_t x = 0; x < cycle->step_table.size(); x++)
		{
			cycle->step_table[x].controler_vec.clear();
		}
		cycle->step_table.clear();
	}

	std::shared_ptr<cCycle::CYCLESTRUCT> cCycle::get_cycles()
	{
		const std::lock_guard<std::mutex> lock(step_mutex);
		assert(cycle != nullptr);
		return cycle;
	}

	void cCycle::set_step_table(std::vector<STEPSTRUCT> step_table)
	{
		assert(cycle != nullptr);
		assert(step_table.size() > 0);
		const std::lock_guard<std::mutex> lock(step_mutex);

		// Sauvegarder les valeurs initiales de jumpcount
		for (auto& step : step_table)
		{
			step.jumpcount_initial = step.jumpcount;
		}

		cycle->step_table = step_table;
	}

	std::vector<STEPSTRUCT> cCycle::get_step_table()
	{
		//assert(cycle->step_table.size() > 0);
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->step_table;
	}

	int cCycle::get_current_loop()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->current_loop;
	}

	void cCycle::set_current_loop(int count)
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->current_loop = count;
	}

	int cCycle::get_current_step()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->current_step;
	}

	void cCycle::set_current_step(int count)
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->current_step = count;
	}

	int cCycle::get_total_step_number()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->total_step;
	}

	void cCycle::set_total_step_number(int count)
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->total_step = count;
	}

	int cCycle::get_total_loop_number()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->total_loop;
	}

	void cCycle::set_total_loop_number(int count)
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->total_loop = count;
	}

	double cCycle::EstimatedDuration()
	{
		std::lock_guard lock(step_mutex);
		const auto& steps = cycle->step_table;
		const size_t size = steps.size();
		std::vector<int> remaining;
		for (const auto& step : steps)
			remaining.push_back(step.jumpto > 0 && static_cast<size_t>(step.jumpto) <= size
				? (std::max)(0, step.jumpcount_initial) : 0);

		// Track the path until a jump expires or a row repeats. A repeated path
		// can be counted in bulk until its first jump runs out.
		std::vector<size_t> seen(size, size), path;
		double seconds = 0;
		size_t row = 0;
		while (row < size)
		{
			if (seen[row] != size)
			{
				int repeats = (std::numeric_limits<int>::max)();
				for (size_t i = seen[row]; i < path.size(); ++i)
					if (remaining[path[i]] > 0)
						repeats = (std::min)(repeats, remaining[path[i]]);

				for (size_t i = seen[row]; i < path.size(); ++i)
				{
					const auto index = path[i];
					seconds += (std::max)(0.0, steps[index].duration) * repeats;
					if (remaining[index] > 0)
						remaining[index] -= repeats;
				}
				path.clear();
				std::fill(seen.begin(), seen.end(), size);
				continue;
			}

			seen[row] = path.size();
			path.push_back(row);
			seconds += (std::max)(0.0, steps[row].duration);
			if (remaining[row] == 0)
			{
				++row;
				continue;
			}
			if (--remaining[row] == 0)
			{
				path.clear();
				std::fill(seen.begin(), seen.end(), size);
			}
			row = steps[row].jumpto - 1;
		}
		return seconds * (1.0 + cycle->total_loop.load());
	}

	void cCycle::reset_jump_counters()
	{
		assert(cycle != nullptr);
		const std::lock_guard<std::mutex> lock(step_mutex);
		
		std::cout << "[*] cCycle::reset_jump_counters() - Resetting all jump counters\n";
		
		for (auto& step : cycle->step_table)
		{
			step.jumpcount = step.jumpcount_initial;
		}
	}

	void cCycle::previous()
	{
		assert(cycle->current_step >= 0);
		const std::lock_guard<std::mutex> lock(step_mutex);
		cycle->current_step--;
	}

	bool cCycle::TryGetCurrentStep(STEPSTRUCT& currentStep)
	{
		std::lock_guard lock(step_mutex);
		const int index = cycle->current_step;
		if (index < 0 || static_cast<size_t>(index) >= cycle->step_table.size())
			return false;

		currentStep = cycle->step_table[index];
		return true;
	}

	cCycle::StepResult cCycle::next()
	{
		std::lock_guard lock(step_mutex);
		const int index = cycle->current_step;
		const auto size = cycle->step_table.size();
		if (index < 0 || static_cast<size_t>(index) >= size)
			return StepResult::Completed;

		auto& step = cycle->step_table[index];
		if (step.jumpcount > 0)
		{
			--step.jumpcount;
			// Jump targets in the grid are one-based.
			if (step.jumpto > 0 && static_cast<size_t>(step.jumpto) <= size)
			{
				cycle->current_step = step.jumpto - 1;
				return StepResult::Jumped;
			}
			std::cout << "[!] Invalid jump target. Continuing sequentially.\n";
		}

		if (static_cast<size_t>(index) + 1 >= size)
			return StepResult::Completed;

		++cycle->current_step;
		return StepResult::Advanced;
	}

	int cCycle::get_jumpto() { return cycle->step_table.at(cycle->current_step).jumpto; }
	int cCycle::get_jumpto(const int index) { return cycle->step_table.at(index).jumpto; }
	int cCycle::get_jumpcount() { return cycle->step_table.at(cycle->current_step).jumpcount; }
	int cCycle::get_jumpcount(const int index) { return cycle->step_table.at(index).jumpcount; }

	double cCycle::get_duration() {
		std::lock_guard lock(step_mutex);
		const int index = cycle->current_step;
		if (index < 0 || static_cast<size_t>(index) >= cycle->step_table.size())
			return 0;

		const auto duration = cycle->step_table[index].duration;
		if(duration <0)
		{
			std::cout << "[!] cCycle::get_duration() - Invalid duration (" << duration << ") at step " << cycle->current_step << ", returning 0\n";
			return 0;
		}
		// OK
		return duration;
	}
	double cCycle::get_duration(const int index) {
		const std::lock_guard<std::mutex> lock(step_mutex);
		return cycle->step_table.at(index).duration;
	}

	void cCycle::set_jumpto(const int jt) { cycle->step_table.at(cycle->current_step).jumpto = jt; }
	void cCycle::set_jumpto(const int jt, const int index) { cycle->step_table.at(index).jumpto = jt; }
	void cCycle::set_jumpcount(const int jc) { cycle->step_table.at(cycle->current_step).jumpcount = jc; }
	void cCycle::set_jumpcount(const int jc, const int index) { cycle->step_table.at(index).jumpcount = jc; }

	void cCycle::set_duration(const double d) { const std::lock_guard<std::mutex> lock(step_mutex); cycle->step_table.at(cycle->current_step).duration = d; }
	void cCycle::set_duration(const double d, const int index) { const std::lock_guard<std::mutex> lock(step_mutex); cycle->step_table.at(index).duration = d; }


