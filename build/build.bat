@echo off
rem Build all eleven converter DLLs.
rem Usage: build.bat <Vc7-folder> <sdk-folder> <dxsdk-summer2004-folder> <dxsdk-dec2004-folder> <nvdds-LIBS-folder>
rem Example: build.bat "C:\Program Files\Microsoft Visual Studio .NET 2003\Vc7" C:\sdk\cod2_sdk C:\sdk\dxsdk_sum2004 C:\sdk\dxsdk_dec2004 C:\sdk\DDS_Utilities\LIBS
if "%~5"=="" (
  echo usage: build.bat ^<Vc7-folder^> ^<sdk-folder^> ^<dxsdk-summer2004-folder^> ^<dxsdk-dec2004-folder^> ^<nvdds-LIBS-folder^>
  exit /b 2
)
python -I "%~dp0build.py" --module all --vc7 "%~1" --sdk "%~2" --dxsdk-summer2004 "%~3" --dxsdk-dec2004 "%~4" --nvdds "%~5" --strict --identical
