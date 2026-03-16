g++ -c -std=c++17 -g -O0 -D_DEBUG -DUSE_SPDLOG -Iinclude -I../fmt/include -I../spdlog/include src/Logger.cpp -o build/MinGWx64/Logger_d.o
ar rcs build/MinGWx64/libLogger_d.a build/MinGWx64/Logger_d.o

g++ -c -std=c++17 -O2 -DNDEBUG -DUSE_SPDLOG -Iinclude -I../fmt/include -I../spdlog/include src/Logger.cpp -o build/MinGWx64/Logger.o
ar rcs build/MinGWx64/libLogger.a build/MinGWx64/Logger.o

