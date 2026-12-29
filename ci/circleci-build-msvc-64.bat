@echo off
rem Keep the template entry point on the same pinned SDK as CircleCI.
call "%~dp0circleci-build-windows64.bat"
exit /b %errorlevel%
