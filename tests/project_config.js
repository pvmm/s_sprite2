// s_sprite2 test harness - MSXgl project config

DoClean   = false;
DoCompile = true;
DoMake    = true;
DoPackage = true;
DoDeploy  = true;
DoRun     = false;

ProjName = "sprite2_test";
ProjModules = [ ProjName ];
LibModules = [ "system", "bios", "vdp", "print", "input", "memory", "debug", "string" ];

AddSources = [ "../sprite2.c", "../sprite2_asm.asm" ];

Machine = "2";
Target = "ROM_32K";

EmulDebug = false;
