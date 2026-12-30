#pragma once

#include <iterator>
#include <vector>

/// Read one row in instrument and channel order. An incomplete row has no valid column mapping.
template<class Instrument>
std::vector<double> ReadSampleRow(const std::vector<Instrument*>& instruments)
{
	std::vector<double> values;
	bool complete = true;
	for (auto* instrument : instruments)
	{
		const auto data = instrument->read();
		if (data.buffer_size > std::size(data.buffer) || data.buffer_size != instrument->chan_count())
		{
			// Keep polling the remaining instruments even when this row must be discarded.
			complete = false;
			continue;
		}
		values.insert(values.end(), data.buffer, data.buffer + data.buffer_size);
	}
	if (!complete)
		values.clear();
	return values;
}
