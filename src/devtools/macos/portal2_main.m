#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int launchError(NSString *reason)
{
	NSAlert *alert = [[NSAlert alloc] init];
	alert.messageText = @"Portal 2 couldn’t start";
	alert.informativeText = reason;
	[alert runModal];
	return EXIT_FAILURE;
}

int main(int argc, char **argv)
{
	@autoreleasepool {
		NSString *root = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"Portal2GameRoot"];
		if (!root || chdir(root.fileSystemRepresentation) != 0)
			return launchError([NSString stringWithFormat:@"The game folder could not be opened at %@.", root]);

		void *module = dlopen("./bin/launcher.dylib", RTLD_NOW);
		int (*launch)(int, char **) = module ? dlsym(module, "LauncherMain") : NULL;
		if (!launch)
			return launchError([NSString stringWithUTF8String:dlerror()]);

		// Source derives its bin and content paths from argv[0].
		char **args = calloc((size_t)argc + 8, sizeof(*args));
		if (!args)
			return EXIT_FAILURE;
		args[0] = (char *)[root stringByAppendingPathComponent:@"portal2_osx"].fileSystemRepresentation;
		int count = 1;
		BOOL hasGame = NO, hasWindowMode = NO, hasShaderAPI = NO;
		for (int i = 1; i < argc; ++i) {
			if (strncmp(argv[i], "-psn_", 5) == 0)
				continue;
			hasGame |= strcmp(argv[i], "-game") == 0;
			hasShaderAPI |= strcmp(argv[i], "-shaderapi") == 0 || strcmp(argv[i], "-noshaderapi") == 0;
			hasWindowMode |= strcmp(argv[i], "-fullscreen") == 0 || strcmp(argv[i], "-full") == 0 ||
				strcmp(argv[i], "-windowed") == 0 || strcmp(argv[i], "-window") == 0;
			args[count++] = argv[i];
		}
		if (!hasGame) {
			args[count++] = "-game";
			args[count++] = "portal2";
		}
		if (!hasWindowMode)
			args[count++] = "-windowed";
		NSString *shader = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"Portal2ShaderAPI"];
		if (shader && !hasShaderAPI) {
			args[count++] = "-shaderapi";
			args[count++] = (char *)shader.UTF8String;
		}
		args[count++] = "-nosteam";
		args[count++] = "-novid";
		int result = launch(count, args);
		free(args);
		return result;
	}
}
