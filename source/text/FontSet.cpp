/* FontSet.cpp
Copyright (c) 2014-2020 by Michael Zahniser

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "FontSet.h"

#include "Font.h"
#if defined(__APPLE__) && defined(ES_GLES)
#include "../ios/StartupLog.h"
#endif

#include <map>
#include <set>

using namespace std;

namespace {
	map<int, Font> fonts;
}



void FontSet::Add(const filesystem::path &path, int size)
{
	if(!fonts.contains(size))
		fonts[size].Load(path);
}



const Font &FontSet::Get(int size)
{
#if defined(__APPLE__) && defined(ES_GLES)
	if(!fonts.contains(size))
	{
		static set<int> missed;
		if(missed.insert(size).second)
			Mobile::Trace("font-miss size=" + to_string(size));
	}
#endif
	return fonts[size];
}

vector<int> FontSet::Sizes()
{
	vector<int> result;
	for(const auto &[size, font] : fonts) result.push_back(size);
	return result;
}
