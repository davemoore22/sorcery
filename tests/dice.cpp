#include "types/dice.hpp"
#include "test_assert.hpp"
#include <array>

int main() {
	using Sorcery::Dice;
	using Sorcery::Test::require;
	const Dice dice{3, 6, -4};
	require(dice.roll_min() == -1, "3d6-4 minimum should be -1");
	require(dice.roll_max() == 14, "3d6-4 maximum should be 14");
	require(Dice{1, 8, 2}.roll_min() == 3, "1d8+2 minimum should be 3");
	require(Dice{}.roll() == 0, "Empty dice should return zero");

	// Replay the same draws as single dice, independent of the standard library's sequence.
	const Dice single{1, 6};
	constexpr auto seed{817294u};
	std::array<int, 32> expected{};
	Dice::_random.seed(seed);
	for (auto &sum : expected) {
		sum = -4;
		for (int die = 0; die < 3; ++die)
			sum += single.roll();
	}
	Dice::_random.seed(seed);
	for (const auto sum : expected)
		require(dice.roll() == sum, "3d6-4 should sum three separate rolls and subtract four once");
}
