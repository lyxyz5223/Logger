set MinGWPath="D:\Qt\Tools\mingw1120_64\bin\g++.exe"
set MSVCPath=D:\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build

set WorkPath=%cd%

rem 打开目录
@REM cd /d %MSVCPath%

rem 设置x64编译环境
call "%MSVCPath%\vcvars64.bat"

rem Build debug version x64
mkdir build\Debugx64
cl /c /Od /MDd /Zi /D_DEBUG /DUSE_SPDLOG /EHsc /std:c++17 /I include /I..\fmt\include /I..\spdlog\include src\Logger.cpp /Fo:build\Debugx64\Logger_d.obj /utf-8 /Fd:build\Debugx64\Logger_d.pdb
lib /NOLOGO /OUT:build\Debugx64\Logger_d.lib build\Debugx64\Logger_d.obj

rem Build release version x64
mkdir build\Releasex64
cl /c /O2 /MD /DNDEBUG /DUSE_SPDLOG /EHsc /std:c++17 /I include /I..\fmt\include src\Logger.cpp /I..\spdlog\include /Fo:build\Releasex64\Logger.obj /utf-8 /Fd:build\Releasex64\Logger.pdb
lib /NOLOGO /OUT:build\Releasex64\Logger.lib build\Releasex64\Logger.obj

rem Create Directory
mkdir build\MinGWx64

rem g++ Build Debug version
%MinGWPath% -c -std=c++17 -g -O0 -D_DEBUG -DUSE_SPDLOG -Iinclude -I../fmt/include -I../spdlog/include src/Logger.cpp -o build/MinGWx64/Logger_d.o
ar rcs build/MinGWx64/libLogger_d.a build/MinGWx64/Logger_d.o

rem g++ Build Release version
%MinGWPath% -c -std=c++17 -O2 -DNDEBUG -DUSE_SPDLOG -Iinclude -I../fmt/include -I../spdlog/include src/Logger.cpp -o build/MinGWx64/Logger.o
ar rcs build/MinGWx64/libLogger.a build/MinGWx64/Logger.o


rem 设置x86编译环境
call "%MSVCPath%\vcvarsamd64_x86.bat"
rem Build debug version x86
mkdir build\Debugx86
cl /c /Od /MDd /Zi /D_DEBUG /DUSE_SPDLOG /EHsc /std:c++17 /I include /I..\fmt\include /I..\spdlog\include src\Logger.cpp /Fo:build\Debugx86\Logger_d.obj /utf-8 /Fd:build\Debugx86\Logger_d.pdb
lib /NOLOGO /OUT:build\Debugx86\Logger_d.lib build\Debugx86\Logger_d.obj

rem Build release version x86
mkdir build\Releasex86
cl /c /O2 /MD /DNDEBUG /DUSE_SPDLOG /EHsc /std:c++17 /I include /I..\fmt\include src\Logger.cpp /I..\spdlog\include /Fo:build\Releasex86\Logger.obj /utf-8 /Fd:build\Releasex86\Logger.pdb
lib /NOLOGO /OUT:build\Releasex86\Logger.lib build\Releasex86\Logger.obj



