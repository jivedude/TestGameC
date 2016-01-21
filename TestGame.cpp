#include <stdint.h>

/* NOTE : 1080p -> 1920x1080 -> 19:6 Display resolutions -> 1366x768
 *
 * Power of 2 Textures
 * 1920 -> 2048 = 128 Pixels of border
 * 1080 ? 1024 + 128 = 1152 -> 72 Pixels of border
 *
 * 1366 -> 1024 + 512 = 1536 : 170 border pixels ?
 * 768 -> 1024: 256 border pixels ?
 */
const int SCREEN_WIDTH = 1366;
const int SCREEN_HEIGHT = 768;

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

#include <time.h>
#include "GameWorld.h"

struct sdl_offscreen_buffer {
	SDL_Texture *Texture;
	void* Memory;

};


static sdl_offscreen_buffer GlobalBackbuffer;
static SDL_Window *Window;

void ResizeBackBuffer(sdl_offscreen_buffer *Buffer, SDL_Renderer *Renderer, uint32 Width, uint32 Height) {

	if (Buffer->Memory)
		free(Buffer->Memory);

	if (Buffer->Texture) {
		SDL_DestroyTexture(Buffer->Texture);
	}

	Buffer->Texture = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, Width, Height);
	if (Buffer->Texture) {
		Buffer->Memory = malloc(Width * Height * 4);
	} else {
		printf("No TEXTURE");
	}
}

void UpdateWindow(SDL_Renderer *Renderer, sdl_offscreen_buffer *Buffer) {

	SDL_SetRenderDrawColor(Renderer, 255, 0, 0, 255);
	SDL_RenderClear(Renderer);

//TODO: Chek why this is slow in Hardware mode
	//Slow function
	int32 Pitch = SCREEN_WIDTH * 4;
	SDL_LockTexture(Buffer->Texture, 0, &Buffer->Memory, &Pitch);
	//SDL_UpdateTexture(Buffer->Texture, 0, Buffer->Memory, SCREEN_WIDTH * 4);
	SDL_UnlockTexture(Buffer->Texture);
	/*SDL_Rect dstRect = {};
	 dstRect.x = 10;
	 dstRect.y = 10;
	 dstRect.h = SCREEN_HEIGHT;
	 dstRect.w = SCREEN_WIDTH;*/
	SDL_RenderCopyEx(Renderer, Buffer->Texture, 0, 0,0,0,SDL_FLIP_VERTICAL);

	SDL_RenderPresent(Renderer);
}

struct game_code {
	void* Handle;
	int lastModifTime;
	game_update_and_render *GameUpdateAndRender;
};

bool checkGameLib(game_code *Game) {
	const char* SourceSoName = "GameWorld-Debug/libGameWorld.so";
	struct stat Stat;
	stat(SourceSoName, &Stat);

	if (Game->lastModifTime != Stat.st_mtim.tv_sec) {
		return true;
	} else {
		return false;
	}
}

static void unloadGameLibrary(game_code *Game) {
	dlclose(Game->Handle);
	Game->Handle = (void*) 0;
}

static game_code loadGameLibrary() {

	game_code Result = { };
	const char* SourceSoName = "GameWorld-Debug/libGameWorld.so";

	struct stat Stat;
	stat(SourceSoName, &Stat);
	Result.lastModifTime = Stat.st_mtim.tv_sec;

	int retries = 0;
	while (retries < 20) {
		Result.Handle = dlopen(SourceSoName, RTLD_LAZY);
		if (!Result.Handle) {
			sleep(1);
			retries++;
		} else {
			break;
		}
		printf("Retry : %d\n", retries);
	}
	if (retries >= 20 && !Result.Handle) {
		fputs(dlerror(), stderr);
		exit(1);
	}
	Result.GameUpdateAndRender = (game_update_and_render *) dlsym(Result.Handle, "GameUpdateAndRender");
	if (!Result.GameUpdateAndRender) {
		fputs(dlerror(), stderr);
		exit(1);
	}
	return Result;
}

DEBUG_READ_ENTIRE_FILE(DebugReadEntireFile) {

	debug_read_result Result = { };
	struct stat Stat;
	stat(FileName, &Stat);
	uint32 FileSize = Stat.st_size;
	int FileD = open(FileName, O_RDONLY);
	if (FileD != -1) {
		Result.Contents = malloc(FileSize);
		if (Result.Contents) {
			uint32 BytesRead = read(FileD, Result.Contents, FileSize);
			printf("BytesRead %d\n", BytesRead);
			if (BytesRead >= 0) {
				printf("BytesRead %d\n", BytesRead);
				Assert(BytesRead == FileSize);
				Result.ContentSize = BytesRead;
			} else {
				//report error
				free(Result.Contents);
				Result.Contents = 0;
			}
		}
		close(FileD);

	} else {
		printf("Error opening File %d - %s\n", errno, strerror(errno));
	}
	return Result;
}

DEBUG_FREE_FILE_MEMORY(DebugFreeFileMemory) {
	free(Memory);
}

static void ProcessKeyboardMessage(game_button_state *ButtonState, bool IsDown) {
	ButtonState->EndedDown = IsDown;
	ButtonState->HalfTransitionCount = 0; // if we need this, we need two input controllers - old to new and reset HalfTransitionCount to 0
}

internal void ToggleFullScreen(SDL_Window *Window) {
	uint32 Flags = SDL_GetWindowFlags(Window);
	if (Flags & SDL_WINDOW_FULLSCREEN_DESKTOP == SDL_WINDOW_FULLSCREEN_DESKTOP) {
		SDL_SetWindowFullscreen(Window, 0);
	} else {
		SDL_SetWindowFullscreen(Window, SDL_WINDOW_FULLSCREEN_DESKTOP);
	}

}

bool HandleEvent(SDL_Event *Event, game_controller_input *KeyboardController) {
	bool ShouldQuit = false;

	switch (Event->type) {
	case SDL_QUIT: {
		printf("SDL_QUIT\n");
		ShouldQuit = true;
	}
		break;

	case SDL_KEYDOWN:
	case SDL_KEYUP: {
		SDL_Keycode KeyCode = Event->key.keysym.sym;
		bool IsDown = (Event->key.state == SDL_PRESSED);
		bool WasDown = false;
		if (Event->key.state == SDL_RELEASED) {
			WasDown = true;
		} else if (Event->key.repeat != 0) {
			WasDown = true;
		}

		// NOTE: In the windows version, we used "if (IsDown != WasDown)"
		// to detect key repeats. SDL has the 'repeat' value, though,
		// which we'll use.
		if (Event->key.repeat == 0) {
			if (KeyCode == SDLK_w) {
				ProcessKeyboardMessage(&KeyboardController->Up, IsDown);
			} else if (KeyCode == SDLK_a) {
				ProcessKeyboardMessage(&KeyboardController->Left, IsDown);
			} else if (KeyCode == SDLK_s) {
				ProcessKeyboardMessage(&KeyboardController->Down, IsDown);
			} else if (KeyCode == SDLK_d) {
				ProcessKeyboardMessage(&KeyboardController->Right, IsDown);
			} else if (KeyCode == SDLK_q) {
			} else if (KeyCode == SDLK_e) {
			} else if (KeyCode == SDLK_UP) {
				ProcessKeyboardMessage(&KeyboardController->ActionUp, IsDown);
			} else if (KeyCode == SDLK_LEFT) {
				ProcessKeyboardMessage(&KeyboardController->ActionLeft, IsDown);
			} else if (KeyCode == SDLK_DOWN) {
				ProcessKeyboardMessage(&KeyboardController->ActionDown, IsDown);
			} else if (KeyCode == SDLK_RIGHT) {
				ProcessKeyboardMessage(&KeyboardController->ActionRight, IsDown);
			} else if (KeyCode == SDLK_ESCAPE) {
				printf("ESCAPE: ");
				if (IsDown) {
					printf("IsDown ");
				}
				if (WasDown) {
					printf("WasDown");
				}
				printf("\n");
			} else if (KeyCode == SDLK_SPACE) {
				ProcessKeyboardMessage(&KeyboardController->Space, IsDown);
			}
			if (IsDown) {
				bool AltKeyWasDown = (Event->key.keysym.mod & KMOD_ALT);
				if (KeyCode == SDLK_F4 && AltKeyWasDown) {
					ShouldQuit = true;
				}
				if (KeyCode == SDLK_RETURN && AltKeyWasDown) {
					ToggleFullScreen(Window);
				}
			}
		}

	}
		break;

	case SDL_WINDOWEVENT: {
		switch (Event->window.event) {
		case SDL_WINDOWEVENT_SIZE_CHANGED: {
			//SDL_Window *Window = SDL_GetWindowFromID(Event->window.windowID);
			//SDL_Renderer *Renderer = SDL_GetRenderer(Window);
			printf("SDL_WINDOWEVENT_SIZE_CHANGED (%d, %d)\n", Event->window.data1, Event->window.data2);
		}
			break;

		case SDL_WINDOWEVENT_FOCUS_GAINED: {
			printf("SDL_WINDOWEVENT_FOCUS_GAINED\n");
		}
			break;

		}
	}
		break;
	}

	return (ShouldQuit);
}

inline void HandleDebugCycleCount(game_memory *Memory) {

	for(int CounterIndex = 0; CounterIndex < ArrayCount(Memory->Counter); ++CounterIndex) {
		debug_cycle_counter *Counter = Memory->Counter + CounterIndex;
		if (Counter->HitCount > 0) {
			printf("%d: %u - %u (%u)\n",CounterIndex,Counter->CycleCount,Counter->HitCount, Counter->CycleCount / Counter->HitCount);
		}

		Counter->CycleCount = 0;
		Counter->HitCount = 0;
	}

}

int main(int argc, char** argv) {

	uint32 REFRESHRATE = 30;
	real32 WantedMSecPerFrame = (1.0f / (real32) REFRESHRATE);
	game_code Game = loadGameLibrary();

	int result = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
	if (result != 0) {
		printf("SDL Init failed");
	}

	Window = SDL_CreateWindow("TestGame", SDL_WINDOWPOS_CENTERED,
	SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, 0); //SDL_WINDOW_FULLSCREEN

	SDL_ShowCursor(SDL_ENABLE); //DEbug show cursor oterwise disable
	SDL_Renderer *Renderer = SDL_CreateRenderer(Window, -1, SDL_RENDERER_SOFTWARE);

	ResizeBackBuffer(&GlobalBackbuffer, Renderer, SCREEN_WIDTH, SCREEN_HEIGHT);

#if DEBUG
	void* BaseAddress=(void*)TeraBytes((uint64)2);
#else
	void* BaseAddress = 0;
#endif

	game_memory GameMemory = { };

	GameMemory.PermanentStorageSize = MegaBytes((uint64 )64);
	GameMemory.PermanentStorage = mmap(BaseAddress, MegaBytes(64), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
			-1, 0);

	GameMemory.TransientStorageSize = MegaBytes((uint64 )256);
	GameMemory.TransientStorage = mmap(BaseAddress, MegaBytes(256), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
			-1, 0);

	GameMemory.DebugReadEntireFile = &DebugReadEntireFile;
	GameMemory.DebugFreeFileMemory = &DebugFreeFileMemory;

	if (!GameMemory.PermanentStorage) {
		exit(1);
	}
	bool GameRunning = true;

	uint64 PerfCountFrequency = SDL_GetPerformanceFrequency();
	uint64 LastCounter = SDL_GetPerformanceCounter();
	game_state *GameState = (game_state *) GameMemory.PermanentStorage;

	game_input Input = { };

	while (GameRunning) {

		if (checkGameLib(&Game)) {
			unloadGameLibrary(&Game);
			Game = loadGameLibrary();
		}

		game_controller_input *KeyboardController = &Input.Controllers[0];

		SDL_Event Event;
		while (SDL_PollEvent(&Event)) {
			if (HandleEvent(&Event, KeyboardController)) {
				GameRunning = false;
			}
		}

		game_offscreen_buffer GameBuffer = { };
		GameBuffer.Memory = GlobalBackbuffer.Memory;
		GameBuffer.Width = SCREEN_WIDTH;
		GameBuffer.Height = SCREEN_HEIGHT;
		GameBuffer.Pitch = 4 * SCREEN_WIDTH;

		Input.dtForFrame = WantedMSecPerFrame;


		//printf("dtForFrame %.04f \n",Input.dtForFrame);

		Game.GameUpdateAndRender(&GameBuffer, &GameMemory, &Input);
		HandleDebugCycleCount(&GameMemory);
		// We need to sleep here! for 60
		//printf("Rendering %.04f \n",((1000.0f * (real64) (End - Start)) / (real64) PerfCountFrequency)) ;

		//uint64 Start = SDL_GetPerformanceCounter();
		UpdateWindow(Renderer, &GlobalBackbuffer);
		//uint64 End = SDL_GetPerformanceCounter();
		//uint32 UpdPerf = End-Start;
#if 0
		//printf("%.04f UpdPerf\n", (real32)UpdPerf / (real32) PerfCountFrequency);
		uint64 EndCounter = SDL_GetPerformanceCounter();
		uint32 Elapsed = EndCounter - LastCounter;
		real32 MSPerFrame = (real32) Elapsed / (real32) PerfCountFrequency;
		real64 FPS = (real64) PerfCountFrequency / (real64) Elapsed;
		printf("%.02f FPS - %.04fMs Elapsed BEFORE SLEEP\n", FPS, MSPerFrame);
		if (MSPerFrame < WantedMSecPerFrame) {

			uint32 Sleep = (uint32) ((WantedMSecPerFrame - MSPerFrame) * 1000.0f * 1000.0f);
			printf("sleeping %d - Elapsed %.04f - Wanted %.04f\n", Sleep, MSPerFrame, WantedMSecPerFrame);
			usleep(Sleep);

		} else {
			//printf("!!!Missed FrameRate!!!");
		}

		Elapsed = EndCounter - LastCounter;
		MSPerFrame = (real32) Elapsed / (real32) PerfCountFrequency;
		FPS = (real64) PerfCountFrequency / (real64) Elapsed;
		printf("%.02f FPS - %.04fMs Elapsed\n", FPS, MSPerFrame);

#endif
		uint64 EndCounter = SDL_GetPerformanceCounter();
		LastCounter = EndCounter;
	}

	// Clean up Resources?

	SDL_Quit();
	return 0;
}
