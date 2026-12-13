@echo off
chcp 65001 >nul
title HUST Library Web App - DSA Nhom 4 (MI3060)
echo ====================================================================
echo   KHOI DONG WEB QUAN LY THU VIEN - NHOM 4 (MI3060)
echo   Dang nap 1.000.000 dau sach va 50.000 doc gia...
echo ====================================================================
cd /d "%~dp0"
start "" "http://localhost:3000"
node web\server.js
pause
