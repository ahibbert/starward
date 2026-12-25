#include <cassert>
#include <fstream>
#include <iterator>
#include <string>

int main()
{
	std::ifstream helpFile("data/_ui/help.txt");
	assert(helpFile);
	const std::string help((std::istreambuf_iterator<char>(helpFile)), {});
	for(const char *topic : {"navigation mobile", "map mobile", "outfitter mobile", "trading mobile", "shipyard mobile"})
		assert(help.find(std::string("help \"") + topic + "\"") != std::string::npos);
	for(const char *topic : {"navigation mobile", "map mobile", "outfitter mobile", "trading mobile", "shipyard mobile"})
	{
		const auto start = help.find(std::string("help \"") + topic + "\"");
		const auto end = help.find("\nhelp \"", start + 1);
		assert(start != std::string::npos && end != std::string::npos);
		for(size_t i = start; i < end; ++i)
			assert(static_cast<unsigned char>(help[i]) < 128);
	}

	std::ifstream shopFile("source/ShopPanel.cpp");
	std::ifstream tradeFile("source/TradingPanel.cpp");
	std::ifstream yardFile("source/ShipyardPanel.cpp");
	assert(shopFile && tradeFile && yardFile);
	const std::string shop((std::istreambuf_iterator<char>(shopFile)), {});
	const std::string trade((std::istreambuf_iterator<char>(tradeFile)), {});
	const std::string yard((std::istreambuf_iterator<char>(yardFile)), {});
	assert(shop.find("DoHelp(\"outfitter mobile\", true)") != std::string::npos);
	assert(shop.find("DoHelp(\"outfitter\", true)") != std::string::npos);
	assert(trade.find("DoHelp(\"trading mobile\")") != std::string::npos);
	assert(trade.find("DoHelp(\"trading\")") != std::string::npos);
	assert(yard.find("DoHelp(\"shipyard mobile\")") != std::string::npos);
	assert(yard.find("DoHelp(\"shipyard\")") != std::string::npos);
	for(const std::string *source : {&shop, &trade, &yard})
		assert(source->find("defined(__APPLE__) && defined(ES_GLES) && !defined(ES_USE_SDL3)") != std::string::npos);
}
