#include "../app/measurements/PollTypes/SampleRow.h"

struct Reading
{
	std::size_t buffer_size;
	double buffer[2];
};

struct Instrument
{
	std::size_t channels;
	Reading reading;
	int reads = 0;

	std::size_t chan_count() const { return channels; }
	Reading read() { ++reads; return reading; }
};

int main()
{
	Instrument first{1, {1, {0.0}}};
	Instrument middle{2, {2, {12.5, -3.0}}};
	Instrument last{1, {1, {42.0}}};
	const std::vector<Instrument*> instruments{&first, &middle, &last};
	const std::vector<double> expected{0.0, 12.5, -3.0, 42.0};
	if (ReadSampleRow(instruments) != expected)
		return 1;

	for (auto count : {0u, 1u, 3u})
	{
		middle.reading.buffer_size = count;
		if (!ReadSampleRow(instruments).empty())
			return 2;
	}
	if (first.reads != 4 || middle.reads != 4 || last.reads != 4)
		return 3;

	middle.reading.buffer_size = 2;
	return ReadSampleRow(instruments) == expected ? 0 : 4;
}
