@echo off
chcp 65001 > nul
cd /d "G:\My Drive\Project\GLUE01"

git add -A

git diff --cached --quiet
if %errorlevel%==0 (
    echo [GLUE01] Khong co thay doi nao moi can day len GitHub.
    exit /b 0
)

git commit -m "Auto update %date% %time%"
git push origin main
echo [GLUE01] Da cap nhat thanh cong len GitHub: origin/main.
