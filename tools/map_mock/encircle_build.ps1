# encircle_check.js가 부르는 점검 도구를 만든다(src/encircle_core.h를 그대로 쓴다). DLL이 아니다: 개발용 실행 파일 하나, build/development/encircle/
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$taskOut=Join-Path $taskRoot 'build\development\encircle';[void][IO.Directory]::CreateDirectory($taskOut)
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231';$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskSdkVersion='10.0.26100.0'
$env:PATH="$taskVc\bin\Hostx64\x64;$env:PATH"
$env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskSdkVersion\ucrt;$taskSdk\Include\$taskSdkVersion\shared;$taskSdk\Include\$taskSdkVersion\um"
$env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskSdkVersion\ucrt\x64;$taskSdk\Lib\$taskSdkVersion\um\x64"
Push-Location -LiteralPath $taskOut
try {& cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'encircle_audit.cpp') /Feencircle_audit.exe;if($LASTEXITCODE -ne 0){throw 'encircle_audit.cpp 빌드 실패'}} finally {Pop-Location}
