#pragma once

namespace menu
{

	struct chord
	{
		bool toggle = false;
		bool quit = false;
	};

	chord poll();
	bool draw();

}
