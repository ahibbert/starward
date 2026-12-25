#include "../../source/ios/CoachMarks.h"

#include <cassert>
#include <string_view>
#include <string>

struct Conditions {
	std::array<std::int64_t, 6> values{};
	std::int64_t Get(const char *name) const
	{
		for(std::size_t i = 0; i < Mobile::CoachMarkConditions.size(); ++i)
			if(name == std::string(Mobile::CoachMarkConditions[i])) return values[i];
		return 0;
	}
	void Set(const char *name, std::int64_t value)
	{
		for(std::size_t i = 0; i < Mobile::CoachMarkConditions.size(); ++i)
			if(name == std::string(Mobile::CoachMarkConditions[i])) values[i] = value;
	}
};

int main()
{
	using namespace Mobile;
	CoachMarkQueue queue;
	queue.Trigger(CoachMark::DEPART, true);
	assert(queue.Active() == CoachMark::DEPART);
	queue.Trigger(CoachMark::STEERING, true);
	assert(queue.Active() == CoachMark::DEPART);
	queue.Dismiss(); // Got it or tap elsewhere has identical effect.
	assert(queue.Seen(CoachMark::DEPART) && queue.Active() == CoachMark::STEERING);
	queue.Dismiss();
	queue.Trigger(CoachMark::STEERING, true);
	assert(queue.Active() == CoachMark::COUNT); // once per pilot
	queue.Trigger(CoachMark::ARRIVAL, true, true);
	assert(queue.Active() == CoachMark::ARRIVAL);
	queue.Expire(CoachMark::ARRIVAL);
	queue.Dismiss();
	assert(queue.Active() == CoachMark::COUNT);
	queue.Trigger(CoachMark::POINT_STEERING, true);
	queue.Skip();
	assert(queue.Active() == CoachMark::COUNT);
	assert(std::string_view(CoachMarkCopy[5]).find("Point steering:") == 0);
	assert(std::string_view(CoachMarkCopy[0]).find("landing pad") != std::string_view::npos);
	for(const char *copy : CoachMarkCopy)
		for(const unsigned char *byte = reinterpret_cast<const unsigned char *>(copy); *byte; ++byte)
			assert(*byte < 128);
	Conditions conditions;
	queue.Load(conditions);
	queue.Trigger(CoachMark::DEPART, true);
	queue.Dismiss();
	bool saved = false;
	queue.SaveSeen(conditions, [&] { saved = true; });
	assert(saved && conditions.Get(CoachMarkConditions[0]) == 1);
	CoachMarkQueue anotherPilot;
	anotherPilot.Load(conditions);
	assert(anotherPilot.Seen(CoachMark::DEPART));
	assert(!anotherPilot.Seen(CoachMark::SERVICES));
	assert(TipsEnabled(false));
	assert(!TipsEnabled(true));
}
