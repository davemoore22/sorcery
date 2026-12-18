#include "types/dice.hpp"
#include "test_assert.hpp"
#include <random>

int main() {
	using Sorcery::Dice;
	using Sorcery::Test::require;
	const Dice dice{3, 6, -4};
	require(dice.roll_min() == -1, "3d6-4 minimum should be -1");
	require(dice.roll_max() == 14, "3d6-4 maximum should be 14");
	require(Dice{1, 8, 2}.roll_min() == 3, "1d8+2 minimum should be 3");
	require(Dice{}.roll() == 0, "Empty dice should return zero");

	// Compare draws on this platform without assuming a particular standard library's sequence.
	std::mt19937_64 reference{817294};
	Dice::_random = reference;
	std::uniform_int_distribution<unsigned int> face{1, 6};
	for (int sample = 0; sample < 32; ++sample) {
		int expected = -4;
		for (int die = 0; die < 3; ++die)
			expected += static_cast<int>(face(reference));
		require(dice.roll() == expected, "3d6-4 should sum three separate rolls and subtract four once");
	}
}
