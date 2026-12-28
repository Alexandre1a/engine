# Roadmap

Finish vkguide.dev

Rewrite some part, for structure purposes

Configure offscreen rendering for imgui (docked viewport)

Separate tooling and core, for shipping
- #ifdef DEBUG for tools
- #ifdef NDEBUG for release

## Todo
Handle readonly dirs, like in nix.  
Use XDG/OS spec, for logfile and config  
Maybe create a creator for logger, instead of opening the file each time( but see with 2 instances writing the same file )  
And the destructor freeing the file, or, if a crash/core dump calls the destructor (verify the info)  
Maybe create a log target to Ram and Console (Semi-Important things, like shaders).  
It could be used to diagnose crashes and have some usefull info (like when a shader fails to load, RAM logs can't be displayed).  
Or, when quitting or crashing (see up for destructors), write to a logfile like `logs_ram.txt`.  
Add more specific log modules, for rendering, descriptor allocation, or core engine functions.  
Use relative form exe paths for assets and shaders  
Switch to the correct logger for things outside of `engine.h` (like descriptors, pipelines, etc...)  
[X] Configure imgui.ini to follow the same logic as logfiles and assets (patch it)  
[X] Fix the crash outside the dev flake (added an error message for missing loader)
