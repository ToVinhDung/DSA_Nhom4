@echo off
cd /d "%~dp0LibraryManagementDSA"
title Nhom 4 - Demo He thong Quan ly Thu vien (DSA - HUST)

REM Tu dong bo sung duong dan MinGW/MSYS2/Dev-Cpp neu g++ chua co trong PATH
where g++ >nul 2>&1
if errorlevel 1 (
    if exist "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" set "PATH=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;%PATH%"
    if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    if exist "C:\msys64\mingw64\bin\g++.exe" set "PATH=C:\msys64\mingw64\bin;%PATH%"
    if exist "C:\mingw64\bin\g++.exe" set "PATH=C:\mingw64\bin;%PATH%"
    if exist "C:\MinGW\bin\g++.exe" set "PATH=C:\MinGW\bin;%PATH%"
)

REM Tu dong chon chuan C++17 hoac C++11 tuy phien ban g++
set "CXX_STD=-std=c++17"
g++ -std=c++17 -x c++ -E - <nul >nul 2>&1
if errorlevel 1 set "CXX_STD=-std=c++11"

:MENU
cls
echo ================================================================
echo   NHOM 4 - DEMO HE THONG QUAN LY THU VIEN (DSA - HUST)
echo   Thu muc lam viec: %CD%
echo ================================================================
echo   [1] Chay chuong trinh chinh (library_app.exe)
echo   [2] Chay 28 Unit Tests & Benchmark (test_benchmark.exe)
echo   [3] Bien dich lai tat ca (.cpp -> .exe)
echo   [4] Mo Terminal trong tai thu muc code (tu go lenh)
echo   [0] Thoat
echo ================================================================
set /p choice="Chon thao tac [0-4]: "

if "%choice%"=="1" goto RUN_APP
if "%choice%"=="2" goto RUN_TEST
if "%choice%"=="3" goto BUILD_ALL
if "%choice%"=="4" goto OPEN_SHELL
if "%choice%"=="0" exit /b 0
goto MENU

:RUN_APP
if not exist "library_app.exe" (
    echo [*] Chua co library_app.exe, dang bien dich [%CXX_STD%]...
    g++ %CXX_STD% -O2 -Wall -Wextra main.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o library_app.exe
    if errorlevel 1 (
        echo [!] Loi bien dich! Kiem tra lai g++ trong PATH.
        pause
        goto MENU
    )
)
cls
library_app.exe
echo.
pause
goto MENU

:RUN_TEST
if not exist "test_benchmark.exe" (
    echo [*] Chua co test_benchmark.exe, dang bien dich [%CXX_STD%]...
    g++ %CXX_STD% -O2 -Wall -Wextra test_benchmark.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o test_benchmark.exe
    if errorlevel 1 (
        echo [!] Loi bien dich! Kiem tra lai g++ trong PATH.
        pause
        goto MENU
    )
)
cls
test_benchmark.exe
echo.
pause
goto MENU

:BUILD_ALL
echo [*] Dang bien dich library_app.exe [%CXX_STD%]...
g++ %CXX_STD% -O2 -Wall -Wextra main.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o library_app.exe
echo [*] Dang bien dich test_benchmark.exe [%CXX_STD%]...
g++ %CXX_STD% -O2 -Wall -Wextra test_benchmark.cpp book_reader.cpp search_sort.cpp queue_stack.cpp category_tree.cpp library_system.cpp -o test_benchmark.exe
echo [OK] Hoan tat bien dich!
pause
goto MENU

:OPEN_SHELL
cls
echo Da mo Terminal tai: %CD%
echo Go 'exit' de quay lai menu hoac dong cua so.
cmd /k
goto MENU
