#include "../ModManager/ModLoadChecks.h"
#include <cassert>
#include <sstream>

int main()
{
	std::istringstream file("\xEF\xBB\xBF  ExampleMod \r\n\nExample2\n");
	std::set<std::string> folders;
	ReadDisabledFolders(file, folders);
	assert(folders.size() == 2);
	assert(IsFolderDisabled(folders, "examplemod"));
	assert(IsFolderDisabled(folders, "Example2"));
	assert(!IsFolderDisabled(folders, "Example"));

	std::vector<std::string> deps;
	const char* ids[] = { "First", "Second", nullptr };
	assert(CopyModDependencies(nullptr, 0, deps));
	assert(!CopyModDependencies(nullptr, 1, deps));
	assert(!CopyModDependencies(ids, -1, deps));
	assert(!CopyModDependencies(ids, 4097, deps));
	assert(!CopyModDependencies(ids, 3, deps) && deps.empty());
	assert(CopyModDependencies(ids, 2, deps));
	assert(deps.size() == 2 && deps[1] == "Second");
}
