@echo off
set keil_compiler_include_floder=%1
set full_name_path=%2
set linker_output_file_name=%3

rd /s /q "bin"
mkdir "bin"

%keil_compiler_include_floder%\..\bin\fromelf.exe --bin -o "bin/" "%full_name_path%"
%keil_compiler_include_floder%\..\bin\fromelf.exe -acd --interleave=source -o "bin\%linker_output_file_name%.disasm" "%full_name_path%"
..\..\..\..\tool\prepend_header\prepend_header.exe -t app_code -p "bin\%linker_output_file_name%.bin" -m 1 -c sha256 -i "..\mp.ini" -a "..\..\..\..\tool\key.json"
..\..\..\..\tool\srec_cat "bin\%linker_output_file_name%.bin" -binary -offset 0x80E000 -o "bin\%linker_output_file_name%.hex" -intel
..\..\..\..\tool\MD5\md5.exe "bin\%linker_output_file_name%.bin"
..\..\..\..\tool\MD5\md5.exe "bin\%linker_output_file_name%_MP.bin"
if exist "bin\%linker_output_file_name%_MP.bin" del "bin\%linker_output_file_name%_MP.bin"
