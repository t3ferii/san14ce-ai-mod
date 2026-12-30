# Several cl.exe side by side for a fixture script (hookret1225-9, 2026-12-25): the terrain fixtures compiled 24 programs one after another
# (130 of 255 s). Dot-source it and call it where the outputs belong, with cl.exe, INCLUDE and LIB set. Each job: Out = the exe, Args = its flags,
# sources and /link part; the objects go to obj\<name>\. The warnings are printed and a failed compile stops the script with its text.
function Invoke-ClParallel($Jobs,[int]$Max=0) {
    if($Max -le 0){$Max=if(Get-Process -Name 'SAN14CE_KO' -ErrorAction SilentlyContinue){3}else{8}}   # as tools/build_split.ps1
    $quote={param([string]$a) if($a -ne '' -and $a -notmatch '[\s"]'){return $a};$b=[regex]::Replace($a,'(\\*)"','$1$1\"');'"'+[regex]::Replace($b,'(\\+)$','$1$1')+'"'}
    $here=(Get-Location).ProviderPath;$cl=(Get-Command cl.exe).Source;$wait=New-Object System.Collections.Queue;foreach($j in $Jobs){$wait.Enqueue($j)}
    $run=New-Object System.Collections.ArrayList;$bad=@()
    while($wait.Count -or $run.Count) {
        while($wait.Count -and $run.Count -lt $Max) {
            $j=$wait.Dequeue();$obj=Join-Path $here ('obj\'+[IO.Path]::GetFileNameWithoutExtension($j.Out));[void][IO.Directory]::CreateDirectory($obj)
            $exe=Join-Path $here $j.Out;if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe -Force}   # a failed compile never leaves the last program to be run
            $psi=New-Object Diagnostics.ProcessStartInfo;$psi.FileName=$cl;$psi.WorkingDirectory=$here;$psi.UseShellExecute=$false;$psi.CreateNoWindow=$true
            $psi.Arguments=(@("/Fo$obj\","/Fe$($j.Out)")+@($j.Args) | ForEach-Object {& $quote ([string]$_)}) -join ' '
            $psi.RedirectStandardOutput=$true;$psi.RedirectStandardError=$true
            $p=[Diagnostics.Process]::Start($psi);[void]$run.Add(@{Job=$j;Proc=$p;Out=$p.StandardOutput.ReadToEndAsync();Err=$p.StandardError.ReadToEndAsync()})
        }
        Start-Sleep -Milliseconds 40
        foreach($r in @($run)) {
            if(-not $r.Proc.HasExited){continue}
            $r.Proc.WaitForExit();$text=($r.Out.Result+$r.Err.Result).TrimEnd();$run.Remove($r)
            if($r.Proc.ExitCode -ne 0){Write-Host $text;$bad+=$r.Job.Out} else {$text -split "`r?`n" | Where-Object {$_ -match 'warning '} | Write-Host}
            $r.Proc.Dispose()
        }
        if($bad.Count){$wait.Clear()}
    }
    if($bad.Count){throw ('Compilation failed: '+($bad -join ', '))}
}
