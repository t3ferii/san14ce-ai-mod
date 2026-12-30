# 설치 관리자 「자료실」 모의 검사 (사용자 2026-12-26). 이 PC 안의 작은 서버에서 받으며, 바깥 네트워크는 쓰지 않는다.
# 정상 · 없는 파일(404) · 도중에 끊김 · 다른 내용 · 서버 오류 · 서버 없음을 모두 지나게 하고, 화면은 숨긴 창을 PNG로 그려 남긴다.
param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Out,[int]$DpiAware=1)
$ErrorActionPreference='Stop'
$P=Split-Path -Parent $PSScriptRoot;$lib=Join-Path $P 'build\library';$ccz=Join-Path $P 'assets\ccz'
if($DpiAware){Add-Type -Namespace Win -Name Dpi -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();';[void][Win.Dpi]::SetProcessDPIAware()}
Add-Type -AssemblyName System.Windows.Forms,System.Drawing,System.Web.Extensions,WindowsFormsIntegration,System.IO.Compression
[Windows.Forms.Application]::EnableVisualStyles();[Windows.Forms.Application]::SetCompatibleTextRenderingDefault($false)
Add-Type -TypeDefinition @'
using System;using System.Collections.Generic;using System.Net;using System.Net.Sockets;using System.Text;using System.Threading;
public class MiniServer {
    public Dictionary<string,byte[]> Files=new Dictionary<string,byte[]>();public Dictionary<string,string> Mode=new Dictionary<string,string>();public List<string> Asked=new List<string>();
    TcpListener l=new TcpListener(IPAddress.Loopback,0);
    public string Start(){l.Start();var t=new Thread(Loop);t.IsBackground=true;t.Start();return "http://127.0.0.1:"+((IPEndPoint)l.LocalEndpoint).Port+"/";}
    public void Stop(){l.Stop();}
    public int Count(string name){int n=0;lock(Asked)foreach(var a in Asked)if(a==name)++n;return n;}
    void Loop(){while(true){TcpClient c;try{c=l.AcceptTcpClient();}catch{return;}try{One(c);}catch{}finally{c.Close();}}}
    void One(TcpClient c){
        var s=c.GetStream();var b=new List<byte>();int x;
        while((x=s.ReadByte())>=0){b.Add((byte)x);int n=b.Count;if(n>3&&b[n-1]==10&&b[n-2]==13&&b[n-3]==10)break;}
        var name=Encoding.ASCII.GetString(b.ToArray()).Split(' ')[1].TrimStart('/');lock(Asked)Asked.Add(name);
        string mode;if(!Mode.TryGetValue(name,out mode))mode="ok";byte[] data;if(!Files.TryGetValue(name,out data))mode="404";
        if(mode=="404"||mode=="500"){var no=Encoding.ASCII.GetBytes("HTTP/1.1 "+mode+" No\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");s.Write(no,0,no.Length);return;}
        if(mode=="bad"){data=(byte[])data.Clone();data[data.Length/2]^=0x55;}
        var head=Encoding.ASCII.GetBytes("HTTP/1.1 200 OK\r\nContent-Length: "+data.Length+"\r\nConnection: close\r\n\r\n");s.Write(head,0,head.Length);
        s.Write(data,0,mode=="cut"?data.Length/2:data.Length);s.Flush();c.Client.Shutdown(SocketShutdown.Send);
    }
}
'@
if(Test-Path -LiteralPath $Out){Remove-Item -LiteralPath $Out -Recurse -Force}
$game=Join-Path $Out 'game';$proj=Join-Path $game 'AI_TacticsMod';[void][IO.Directory]::CreateDirectory($proj)
[IO.File]::WriteAllText((Join-Path $game 'SAN14CE_KO.exe'),'fixture')
$script:n=0
function Check($ok,[string]$what){$script:n++;if(-not $ok){throw ('FAILED: '+$what)}}
$asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($Exe))
$any=[Reflection.BindingFlags]'Instance,Static,Public,NonPublic'
$L=$asm.GetType('AiTacticsInstaller.Library')
function Get-Inner($e){while($e.InnerException -and ($e -is [Management.Automation.MethodInvocationException] -or $e -is [Reflection.TargetInvocationException])){$e=$e.InnerException};$e}
function Invoke-L([string]$name){   # 안쪽 예외를 그대로 던진다
    $raw=New-Object object[] $args.Count;for($k=0;$k -lt $args.Count;$k++){$raw[$k]=$args[$k].psobject.BaseObject}
    try{$r=$L.GetMethod($name,[type[]]@($raw|ForEach-Object{$_.GetType()})).Invoke($null,$raw)}catch{throw (Get-Inner $_.Exception)}
    ,$r
}
function Get-Tries([string]$name,[string]$sha,[long]$bytes){   # 실패의 설명 글
    try{[void]$L.GetMethod('Download').Invoke($null,[object[]]@($name,$sha,$bytes,$null));''}catch{$L.GetMethod('Explain').Invoke($null,[object[]]@(Get-Inner $_.Exception))}
}
$utf=New-Object Text.UTF8Encoding $false
function Read-Text([string]$file){$utf.GetString([IO.File]::ReadAllBytes($file))}
function Get-Sum([byte[]]$b){Invoke-L 'Sha' $b}

# --- 목록: 실제 목록이 모두 읽히고, 이상한 이름·값은 버려진다.
$listText=Read-Text (Join-Path $lib 'library.json');$real=Invoke-L 'Parse' $listText
Check ($real.Arts.Count -eq 2 -and $real.Scenes.Count -ge 11) 'the real list is read whole'
Check (@($real.Scenes|Where-Object{$_.Picture.Length -lt 5000 -or $_.Text.Length -lt 20 -or -not $_.People}).Count -eq 0) 'every scenario has a picture and words'
$h64='a'*64;$h16='b'*16
$odd=@(@{title='..\..\x'},@{title='a/b'},@{title=''},@{title=('가'*41)},@{title='끝점.'},@{title='좋음';file='..\x.zip'},@{title='좋음';file='x.exe'},@{title='좋음';sha256='zz'},@{title='좋음';check='12'},@{title='좋음';bytes=0},@{title='좋음';bytes=999999999})
$rows=@(foreach($o in $odd){$r=@{id='x';title='t';text='';people='';file='x_1.zip';sha256=$h64;check=$h16;bytes=5;older=@();mod='';picture='!!'};foreach($k in $o.Keys){$r[$k]=$o[$k]};$r})
$json=(@{schema=1;assets=@(@{id='other';name='x';file='x.pack';sha256=$h64;bytes=5;makes=@($h64)},@{id='band_portraits';name='x';file='x.pack';sha256=$h64;bytes=5;makes=@()});scenarios=$rows}|ConvertTo-Json -Depth 5)
$none=Invoke-L 'Parse' $json;Check ($none.Arts.Count -eq 0 -and $none.Scenes.Count -eq 0) 'odd names and values are dropped'
# cast1228-7: 시나리오는 512 MB까지, 그림 묶음과 목록은 64 MB까지.
foreach($c in @(@(64MB,1),@(275MB,1),@((512MB-1),1),@(512MB,0),@(3GB,0))){
    $json=(@{schema=1;assets=@();scenarios=@(@{id='x';title='큰 것';file='x_1.zip';sha256=$h64;check=$h16;bytes=[long]$c[0];older=@();mod='';picture=''})}|ConvertTo-Json -Depth 5)
    Check ((Invoke-L 'Parse' $json).Scenes.Count -eq $c[1]) ("a scenario of $($c[0]) bytes")
}
$art64=$real.Arts[1];$json=(@{schema=1;scenarios=@();assets=@(@{id=$art64.Id;name='x';file='x.pack';sha256=$h64;raw_sha256='';bytes=[long]64MB;makes=@($art64.Makes)})}|ConvertTo-Json -Depth 5)
Check ((Invoke-L 'Parse' $json).Arts.Count -eq 0 -and (Invoke-L 'Parse' $json.Replace('67108864','67108863')).Arts.Count -eq 1) 'a pack of pictures stays under 64 MB'
$threw=$false;try{[void](Invoke-L 'Parse' '{"schema":2}')}catch{$threw=$true};Check $threw 'another schema is refused'
Check ((Invoke-L 'FileCheck' ([Text.Encoding]::ASCII.GetBytes('san14'))) -eq 'bc49d5d9436a67f2') 'the same file check as the editor'

# --- 바깥 주소로는 검사 중에 접속하지 않는다.
Check ((Get-Tries 'library.json' $h64 5) -like '*인터넷*') 'no network from a test window'
$srv=New-Object MiniServer;$url=$srv.Start();$L.GetField('Url').SetValue($null,$url)
foreach($f in [IO.Directory]::GetFiles($lib)){$srv.Files[[IO.Path]::GetFileName($f)]=[IO.File]::ReadAllBytes($f)}

# --- 받기: 정상, 그리고 틀린 다섯 가지.
$zip=$real.Scenes[0]
Check ((Get-Tries $zip.Asset $zip.Sha $zip.Bytes) -eq '') 'a good download'
foreach($c in @(@('404','*찾지 못했습니다*',1),@('500','*응답하지 않습니다*',3),@('cut','*인터넷 연결*',3),@('bad','*온전하지 않습니다*',3))){
    $srv.Mode[$zip.Asset]=$c[0];$srv.Asked.Clear();$said=Get-Tries $zip.Asset $zip.Sha $zip.Bytes
    Check ($said -like $c[1]) ('says why: '+$c[0]+' -> '+$said);Check ($srv.Count($zip.Asset) -eq $c[2]) ('tries for '+$c[0]+': '+$srv.Count($zip.Asset))
}
[void]$srv.Mode.Remove($zip.Asset);Check ((Get-Tries $zip.Asset $zip.Sha 5) -like '*온전하지*') 'a file longer than the list says is cut off'

# --- 그림 묶음: 배포하던 파일과 한 바이트도 다르지 않다.
$names=@{ccz_sprites=@('ccz_units.bin','ccz_catalog.bin');band_portraits=@('band_portraits.bin')}
[IO.File]::WriteAllText((Join-Path $proj 'library.json'),$listText,$utf)
$features=[Collections.Generic.List[string]]@('ccz.bands');$missing=$L.GetMethod('Missing')
Check (@($missing.Invoke($null,[object[]]@($proj.psobject.BaseObject,$features.psobject.BaseObject))).Count -eq 2) 'band troops need both packs'
foreach($a in $real.Arts){
    [void](Invoke-L 'Install' $proj $a $srv.Files[$a.Asset])
    foreach($f in $names[$a.Id]){Check ((Get-FileHash -LiteralPath (Join-Path $proj "assets\ccz\$f")).Hash -eq (Get-FileHash -LiteralPath (Join-Path $ccz $f)).Hash) ('restored byte for byte: '+$f)}
    Check (Invoke-L 'Have' $proj $a) ('known as received: '+$a.Id)
}
Check (@($missing.Invoke($null,[object[]]@($proj.psobject.BaseObject,$features.psobject.BaseObject))).Count -eq 0) 'nothing more to receive'
$broken=[byte[]]$srv.Files[$real.Arts[0].Asset].Clone();$broken[[int]($broken.Length/2)]=$broken[[int]($broken.Length/2)] -bxor 255
$threw='';try{[void](Invoke-L 'Install' $proj $real.Arts[0] $broken)}catch{$threw=$_.Exception.GetType().Name};Check ($threw -eq 'InvalidDataException') ('a broken pack is refused: '+$threw)
Check (Invoke-L 'Have' $proj $real.Arts[0]) 'and the good files stay'
[IO.File]::WriteAllText((Join-Path $proj 'assets\ccz\ccz_units.bin'),'broken');Check (-not (Invoke-L 'Have' $proj $real.Arts[0])) 'a changed file is noticed'
Remove-Item -LiteralPath (Join-Path $proj 'assets\ccz') -Recurse -Force;Remove-Item -LiteralPath (Join-Path $proj 'updates\received.json')
[void](Invoke-L 'Forget' $proj);Check (@($missing.Invoke($null,[object[]]@($proj.psobject.BaseObject,$features.psobject.BaseObject))).Count -eq 0) 'a version older than the library asks for nothing'

# --- 시나리오: 편집기와 같은 기록(글자 하나까지).
function New-Scene([string]$title,[string]$body,[string[]]$older,[string]$art=''){
    $data=$utf.GetBytes($body);$ms=New-Object IO.MemoryStream;$z=New-Object IO.Compression.ZipArchive $ms,'Create',$true;$e=$z.CreateEntry($title+'.s14scn');$st=$e.Open();$st.Write($data,0,$data.Length);$st.Dispose()
    if($art){$more=$utf.GetBytes($art);$st=$z.CreateEntry($title+'.s14art').Open();$st.Write($more,0,$more.Length);$st.Dispose()}
    $z.Dispose();$s=[Activator]::CreateInstance($asm.GetType('AiTacticsInstaller.Library+Scene'));$s.Title=$title;$s.Check=(Invoke-L 'FileCheck' $data);$s.Older=$older;$s.Mod='';$zipped=$ms.ToArray();$s.Sha=(Get-Sum $zipped);$s.Bytes=$zipped.Length;$s.Asset='t.zip'
    @{Scene=$s;Zip=$zipped;Text=$body}
}
$none=0;$got=1;$newer=2;$gone=3
$list=Join-Path $proj 'assets\scenarios\battles\list.txt';$given=Join-Path $proj 'data\scenario_editor\packs.txt';$folder=Join-Path $proj '시나리오'
$v1=New-Scene '시험 전장' 'one' @();$v2=New-Scene '시험 전장' 'two' @($v1.Scene.Check);$mine=Join-Path $folder '시험 전장.s14scn'
Check (Invoke-L 'First' $proj) 'nothing received yet';Check ((Invoke-L 'State' $proj $v1.Scene) -eq $none) 'state: not received'
Check ((Invoke-L 'Install' $proj $v1.Scene $v1.Zip $false) -eq 0) 'placed'
Check ((Read-Text $list) -ceq "san14-scenario-pack 1`n$($v1.Scene.Check) 시험 전장.s14scn`n") 'list.txt as the editor reads it'
Check ((Read-Text $given) -ceq "san14-scenario-packs-given 1`nbattles $($v1.Scene.Check) 시험 전장.s14scn`n") 'packs.txt as the editor writes it'
Check ((Read-Text $mine) -ceq 'one' -and (Invoke-L 'State' $proj $v1.Scene) -eq $got -and -not (Invoke-L 'First' $proj)) 'received'
Check ((Invoke-L 'State' $proj $v2.Scene) -eq $newer) 'state: a newer one'
Check ((Invoke-L 'Install' $proj $v2.Scene $v2.Zip $false) -eq 0 -and (Read-Text $mine) -ceq 'two') 'an untouched file is replaced in place'
Check ((Invoke-L 'State' $proj $v1.Scene) -eq $got) 'an unknown value is not called old'
[IO.File]::WriteAllText($mine,'edited',$utf);$v3=New-Scene '시험 전장' 'three' @($v1.Scene.Check,$v2.Scene.Check)
Check ((Invoke-L 'Install' $proj $v3.Scene $v3.Zip $false) -eq 2 -and (Read-Text $mine) -ceq 'edited') 'an edited file is left alone'
Check ((Read-Text $given) -like "*battles $($v2.Scene.Check) 시험*") 'and the editor still sees the newer one to give'
Remove-Item -LiteralPath $mine;Check ((Invoke-L 'State' $proj $v3.Scene) -eq $gone) 'state: deleted by the player'
Check ((Invoke-L 'Install' $proj $v3.Scene $v3.Zip $false) -eq 0 -and (Read-Text $mine) -ceq 'three') 'received again after deleting'
# audit1226-5: 고친 것 옆에 「새 …」가 들어간 뒤 고친 것을 지웠으면, 새 판을 받아도 지운 것은 다시 생기지 않는다.
[IO.File]::WriteAllText($mine,'edited',$utf);$beside=Join-Path $folder '새 시험 전장.s14scn';[IO.File]::WriteAllText($beside,'four',$utf)
$v4=New-Scene '시험 전장' 'four' @($v3.Scene.Check);$v5=New-Scene '시험 전장' 'five' @($v3.Scene.Check,$v4.Scene.Check)
[IO.File]::WriteAllText($given,"san14-scenario-packs-given 1`nbattles $($v4.Scene.Check) 시험 전장.s14scn`nbattles $($v4.Scene.Check) 새 시험 전장.s14scn`n",$utf);Remove-Item -LiteralPath $mine
Check ((Invoke-L 'State' $proj $v5.Scene) -ne $gone) 'state: the one beside it is still there'
Check ((Invoke-L 'Install' $proj $v5.Scene $v5.Zip $false) -eq 2 -and -not (Test-Path -LiteralPath $mine)) 'a deleted scenario does not come back with a newer version'
Check ((Read-Text $given) -like "*battles $($v4.Scene.Check) 시험 전장*" -and (Read-Text $beside) -ceq 'four') 'and the editor gives the newer one to the copy beside it'
Remove-Item -LiteralPath $beside
$w=New-Scene '남의 것' 'ours' @();$theirs=Join-Path $folder '남의 것.s14scn';[IO.File]::WriteAllText($theirs,'theirs',$utf)
Check ((Invoke-L 'Install' $proj $w.Scene $w.Zip $false) -eq 3 -and (Read-Text $theirs) -ceq 'theirs') 'a file of the same name is never overwritten'
$r=New-Scene '켜 둔 채' 'run' @();Check ((Invoke-L 'Install' $proj $r.Scene $r.Zip $true) -eq 1 -and -not (Test-Path -LiteralPath (Join-Path $folder '켜 둔 채.s14scn'))) 'while the game runs the editor gives it at the next start'
Check ((Read-Text $given) -notlike '*켜 둔 채*') 'and its record is left to the running game'
# audit1226-2: 게임이 켜져 있을 때 지운 것을 다시 받으면 파일만 돌아온다. packs.txt는 게임의 것이라 쓰지 않는다.
$q1=New-Scene '다시 받기' 'one' @();$q2=New-Scene '다시 받기' 'two' @($q1.Scene.Check);$back=Join-Path $folder '다시 받기.s14scn'
[void](Invoke-L 'Install' $proj $q1.Scene $q1.Zip $false);Remove-Item -LiteralPath $back;$before=Read-Text $given
Check ((Invoke-L 'Install' $proj $q2.Scene $q2.Zip $true) -eq 1 -and (Read-Text $back) -ceq 'two' -and (Read-Text $given) -ceq $before) 'asked for again while the game runs: the file is back, the record of the game is not touched'
Check ((Invoke-L 'State' $proj $q2.Scene) -eq $got) 'and it counts as received'
# audit1226-2: 새 얼굴·전법 그림이 든 시나리오는 그림 파일(.s14art)이 함께 온다.
$p1=New-Scene '그림 전장' 'one' @() 'faces1';$p2=New-Scene '그림 전장' 'two' @($p1.Scene.Check) 'faces2';$p3=New-Scene '그림 전장' 'three' @($p2.Scene.Check);$art=Join-Path $folder '그림 전장.s14art';$shelfArt=Join-Path $proj 'assets\scenarios\battles\그림 전장.s14art'
[IO.File]::WriteAllText($art,'theirs',$utf)
Check ((Invoke-L 'Install' $proj $p1.Scene $p1.Zip $false) -eq 0 -and (Read-Text $art) -ceq 'theirs' -and (Read-Text (Join-Path $folder '그림 전장 (그림).s14art')) -ceq 'faces1' -and (Read-Text $shelfArt) -ceq 'faces1') 'its pictures come too, beside a file that is not ours'
Check ((Invoke-L 'Install' $proj $p2.Scene $p2.Zip $false) -eq 0 -and (Read-Text $art) -ceq 'faces2' -and (Read-Text $shelfArt) -ceq 'faces2') 'the pictures of the newer one take the place of the older'
[void](Invoke-L 'Install' $proj $p3.Scene $p3.Zip $false);Check (-not (Test-Path -LiteralPath $shelfArt)) 'a version without pictures leaves none for the editor to give'
$odd=New-Scene '그림 가' 'x' @() 'faces';$odd.Scene.Title='그림 나';$threw='';try{[void](Invoke-L 'Install' $proj $odd.Scene $odd.Zip $false)}catch{$threw=$_.Exception.GetType().Name};Check ($threw -eq 'InvalidDataException') 'names inside the zip must be those of the list'
$bad=New-Scene '다른 내용' 'x' @();$bad.Scene.Check=$h16;$threw='';try{[void](Invoke-L 'Install' $proj $bad.Scene $bad.Zip $false)}catch{$threw=$_.Exception.GetType().Name};Check ($threw -eq 'InvalidDataException') 'another content is refused'
$wrong=New-Scene '이름 가' 'x' @();$wrong.Scene.Title='이름 나';$threw='';try{[void](Invoke-L 'Install' $proj $wrong.Scene $wrong.Zip $false)}catch{$threw=$_.Exception.GetType().Name};Check ($threw -eq 'InvalidDataException') 'another name inside the zip is refused'
$keep=Join-Path $Out 'editor';[void][IO.Directory]::CreateDirectory($keep);Copy-Item -LiteralPath $list,$given -Destination $keep   # tests/… 편집기 코드로 다시 읽어 보는 자료
Remove-Item -LiteralPath (Join-Path $proj 'assets'),(Join-Path $proj 'data'),$folder -Recurse -Force
[void](Invoke-L 'Decline' $proj);Check ((Read-Text $list) -ceq "san14-scenario-pack 1`n" -and -not (Invoke-L 'First' $proj)) 'declined once: not asked again';Remove-Item -LiteralPath (Join-Path $proj 'assets') -Recurse -Force

# --- 창
$form=[Activator]::CreateInstance($asm.GetType('AiTacticsInstaller.MainForm'),$any,$null,[object[]]@($game.psobject.BaseObject,$game.psobject.BaseObject),$null)
$type=$form.GetType()
function Get-F([string]$name){,$type.GetField($name,$any).GetValue($form)}
function Invoke-M([string]$name,[object[]]$a){$raw=New-Object object[] $a.Count;for($k=0;$k -lt $a.Count;$k++){$raw[$k]=$a[$k].psobject.BaseObject};$type.GetMethod($name,$any).Invoke($form.psobject.BaseObject,$raw)}
function Wait-Ui([scriptblock]$until,[int]$ms){$w=[Diagnostics.Stopwatch]::StartNew();while(-not (& $until) -and $w.ElapsedMilliseconds -lt $ms){[Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 5};[Windows.Forms.Application]::DoEvents()}
function Save-Shot([string]$name){[Windows.Forms.Application]::DoEvents();$b=New-Object Drawing.Bitmap $form.Width,$form.Height;$form.DrawToBitmap($b,(New-Object Drawing.Rectangle 0,0,$form.Width,$form.Height));$b.Save((Join-Path $Out ($name+'.png')));$b.Dispose()}
function Get-Card([string]$title){(Get-F 'cards')|Where-Object{$_.AccessibleName -eq $title}|Select-Object -First 1}
function Test-Fit([string]$when){
    $cards=(Get-F 'cards').ToArray()
    foreach($c in $cards){Check ($c.Right -le $c.Parent.ClientSize.Width) ("card inside the page: $($c.AccessibleName) $when");Check ($c.Height -ge $c.Fit($c.Width)) ("card holds its words: $($c.AccessibleName) $when")}
    for($i=0;$i -lt $cards.Count;$i++){for($j=$i+1;$j -lt $cards.Count;$j++){Check (-not $cards[$i].Bounds.IntersectsWith($cards[$j].Bounds)) ("cards apart $when")}}
    $f=Get-F 'folderButton';$all=Get-F 'allButton';Check ($f.Left -ge 0 -and $f.Right -le $all.Left -and $all.Right -le $all.Parent.ClientSize.Width) ("top buttons fit $when")
}
$srv.Mode['library.json']='404'
$form.ShowInTaskbar=$false;$form.StartPosition='Manual';$form.Location=New-Object Drawing.Point -32000,-32000;$form.Opacity=0
$form.Show();$form.WindowState='Normal';[Windows.Forms.Application]::DoEvents()
Invoke-M 'ShowTab' @('자료실');[Windows.Forms.Application]::DoEvents()
Check (-not (Get-F 'footer').Visible) 'the library has its own buttons'
Check (-not (Get-F 'allButton').Enabled) 'nothing to receive before the list'
[void]$srv.Mode.Remove('library.json');Invoke-M 'FetchShelf' @();Wait-Ui {(Get-F 'cards').Count -gt 0} 5000
Check ((Get-F 'cards').Count -eq $real.Scenes.Count+2) 'one card for each thing'
Check (-not (Get-F 'allButton').Enabled -and (Get-F 'libraryMessage').Text -like '*설치한 뒤*') 'says why it cannot receive yet'
$min=$form.MinimumSize;$usual=$form.Size
Save-Shot 'before_install'
# 설치된 모습으로 바꾼다.
[void][IO.Directory]::CreateDirectory((Join-Path $proj 'backup'))
# 모드 판의 조건: 낮은 공개판은 막고, 옛 번호를 쓰는 우리 로컬 설치본(v18.8.7-localN)은 막지 않는다.
foreach($v in @(@('v18.8.7',$false),@('v18.8.7-local761',$true),@('v19.2',$true))){
    [IO.File]::WriteAllText((Join-Path $proj 'backup\input_state.json'),('{"release_version":"'+$v[0]+'"}'));(Get-F 'libraryMessage').Text='';Invoke-M 'RefreshLibrary' @()
    $need=@($real.Scenes|Where-Object{$_.Mod -eq 'v19.2'}).Count;$all=$real.Scenes.Count
    Check ($need -gt 0 -and (Get-F 'allButton').Enabled -eq ($v[1] -or $need -lt $all) -and ($v[1] -eq ((Get-F 'allButton').Text -like "모두 받기 ($all*"))) ("$($v[0]): "+(Get-F 'allButton').Text)
}
Check ((Get-F 'allButton').Enabled -and (Get-F 'allButton').Text -like "모두 받기 ($($real.Scenes.Count)개*") ('button: '+(Get-F 'allButton').Text)
foreach($size in @($min,$usual,(New-Object Drawing.Size ([int]($usual.Width*1.35)),$usual.Height))){$form.Size=$size;[Windows.Forms.Application]::DoEvents();Test-Fit "at $size";Save-Shot ('library_'+$size.Width)}
$form.Size=$usual;[Windows.Forms.Application]::DoEvents()
$title=$real.Scenes[0].Title;$busy={-not (Get-F 'busy')}
(Get-Card $title).Action.PerformClick();Check (Get-F 'busy') 'busy while receiving';Wait-Ui $busy 20000
Check ((Get-Card $title).StateText -eq '✓ 받음' -and -not (Get-Card $title).Action.Visible -and (Test-Path -LiteralPath (Join-Path $folder ($title+'.s14scn')))) 'one scenario received from its card'
$second=@($real.Scenes|Select-Object -Skip 1|Where-Object{$_.Older.Count})[0];$srv.Mode[$second.Asset]='404';(Get-Card $second.Title).Action.PerformClick();Wait-Ui $busy 20000
Check ((Get-F 'libraryMessage').Text -like '*찾지 못했습니다*' -and (Get-Card $second.Title).Action.Enabled) 'a failure says why and can be tried again';[void]$srv.Mode.Remove($second.Asset)
(Get-F 'allButton').PerformClick();Wait-Ui $busy 60000
Check (@($real.Scenes|Where-Object{(Invoke-L 'State' $proj $_) -ne $got}).Count -eq 0 -and (Get-F 'allButton').Text -eq '모두 받음') 'all received'
Remove-Item -LiteralPath (Join-Path $folder ($second.Title+'.s14scn'));Invoke-M 'RefreshLibrary' @()
Check ((Get-Card $second.Title).Action.Text -like '다시 받기*' -and (Get-F 'allButton').Text -eq '모두 받음') 'a deleted one waits for the player'
if($second.Older.Count){foreach($one in $list,$given){[IO.File]::WriteAllText($one,((Read-Text $one) -replace $second.Check,$second.Older[0]),$utf)}}   # 지난 판을 받아 고친 사람
[IO.File]::WriteAllText((Join-Path $folder ($second.Title+'.s14scn')),'edited',$utf);Invoke-M 'RefreshLibrary' @()
if($second.Older.Count){Check ((Get-Card $second.Title).Action.Text -like '새 판 받기*' -and (Get-F 'tabButtons')['자료실'].Text -like '*●*') 'a newer one is marked on the menu'}
Save-Shot 'library_states'
$shelf=Get-F 'libraryShelf';$shelf.AutoScrollPosition=New-Object Drawing.Point 0,99999;[Windows.Forms.Application]::DoEvents();Save-Shot 'library_arts';$shelf.AutoScrollPosition=New-Object Drawing.Point 0,0
# 받아 둔 파일 넣기: 이름이 아니라 내용으로 안다.
$file=Join-Path $Out 'renamed.zip';[IO.File]::WriteAllBytes($file,$srv.Files[$second.Asset]);$type.GetMethod('ImportLibraryFiles',$any).Invoke($form,[object[]]@(,[string[]]@($file)));Wait-Ui $busy 20000
Check ((Get-F 'libraryMessage').Text -like '*새*' -and (Read-Text (Join-Path $folder ($second.Title+'.s14scn'))) -ceq 'edited') 'a file received elsewhere; the edited one stays'
$file=Join-Path $Out 'other.zip';[IO.File]::WriteAllText($file,'no');$type.GetMethod('ImportLibraryFiles',$any).Invoke($form,[object[]]@(,[string[]]@($file)));Check ((Get-F 'libraryMessage').Text -like '*other.zip*') 'an unknown file is named'

# cast1228-7: 64 MB보다 큰 시나리오. 받기, 넣기, 받아 둔 파일 넣기를 모두 지난다.
$pictures=New-Object byte[] (70MB);(New-Object Random 7).NextBytes($pictures);$words=$utf.GetBytes('big')
$ms=New-Object IO.MemoryStream;$z=New-Object IO.Compression.ZipArchive $ms,'Create',$true
foreach($e in @(@('큰 전장.s14scn',$words),@('큰 전장.s14art',$pictures))){$st=$z.CreateEntry($e[0],[IO.Compression.CompressionLevel]::NoCompression).Open();$st.Write($e[1],0,$e[1].Length);$st.Dispose()}
$z.Dispose();$bigZip=$ms.ToArray();$ms.Dispose();$bigArt=Join-Path $folder '큰 전장.s14art';$sum=Get-Sum $pictures
$card=(Get-F 'cards')|Where-Object{$_.Item.GetType().Name -eq 'Scene'}|Select-Object -First 1;$big=$card.Item;$keys='Title','Asset','Sha','Bytes','Check','Older','Mod';$was=@{};foreach($k in $keys){$was[$k]=$big.$k}   # 창이 아는 시나리오 하나를 큰 것으로 바꾼다
$big.Title='큰 전장';$big.Asset='big_1.zip';$big.Sha=(Get-Sum $bigZip);$big.Bytes=$bigZip.Length;$big.Check=(Invoke-L 'FileCheck' $words);$big.Older=[string[]]@();$big.Mod='';$srv.Files['big_1.zip']=$bigZip
$srv.Mode['big_1.zip']='cut';Check ((Get-Tries $big.Asset $big.Sha $big.Bytes) -like '*인터넷 연결*') 'a big file that breaks off is refused';[void]$srv.Mode.Remove('big_1.zip')
Invoke-M 'RefreshLibrary' @();$card.Action.PerformClick();Wait-Ui $busy 60000
Check ($card.StateText -eq '✓ 받음' -and (Get-Sum ([IO.File]::ReadAllBytes($bigArt))) -eq $sum) ('a scenario over 64 MB is received whole: '+(Get-F 'libraryMessage').Text)
Remove-Item -LiteralPath $bigArt,(Join-Path $folder '큰 전장.s14scn');$file=Join-Path $Out 'big.zip';[IO.File]::WriteAllBytes($file,$bigZip)
$type.GetMethod('ImportLibraryFiles',$any).Invoke($form,[object[]]@(,[string[]]@($file)));Wait-Ui $busy 60000;Remove-Item -LiteralPath $file
Check ((Test-Path -LiteralPath $bigArt) -and (Get-Sum ([IO.File]::ReadAllBytes($bigArt))) -eq $sum) ('and from a file received elsewhere: '+(Get-F 'libraryMessage').Text)
Check (@(Get-ChildItem -LiteralPath $proj -Recurse -Filter '*.part').Count -eq 0) 'no half file is left'
foreach($k in $keys){$big.$k=$was[$k]};[void]$srv.Files.Remove('big_1.zip');$pictures=$null;$bigZip=$null

# --- 설치할 때 받기: 켠 기능의 그림, 받지 못하면 그 기능만 끈다.
[IO.File]::WriteAllText((Join-Path $proj 'library.json'),$listText,$utf);Invoke-M 'LoadShelf' @()
$values=Get-F 'values';$fill=$type.GetMethod('Fill',$any)
function Invoke-Fill([string[]]$f,[bool]$scenes){,$fill.Invoke($form,[object[]]@(([Collections.Generic.List[string]]$f).psobject.BaseObject,$scenes))}
$srv.Mode['band_portraits_1.pack']='404';$lost=Invoke-Fill @('ccz.ccz_sprites','ccz.bands') $false
Check ($lost.Count -eq 1 -and $lost[0] -eq 'ccz.bands' -and (Test-Path -LiteralPath (Join-Path $proj 'assets\ccz\ccz_units.bin'))) 'only the feature without its pictures is lost'
$values['ccz.bands']=1;[void]$type.GetMethod('TurnOff',$any).Invoke($form,[object[]](,$lost.psobject.BaseObject))
Check ($values['ccz.bands'] -eq 0 -and (Get-F 'fillNote') -like '*의용병*껐습니다*') ('turned off and said so: '+(Get-F 'fillNote'))
[void]$srv.Mode.Remove('band_portraits_1.pack');Check ((Invoke-Fill @('ccz.ccz_sprites','ccz.bands') $false).Count -eq 0) 'received at the next try'
Remove-Item -LiteralPath (Join-Path $proj 'assets'),(Join-Path $proj 'data'),$folder -Recurse -Force
$srv.Asked.Clear();Check ((Invoke-Fill @() $true).Count -eq 0 -and @($real.Scenes|Where-Object{(Invoke-L 'State' $proj $_) -ne $got}).Count -eq 0) 'the first install receives every scenario'
Remove-Item -LiteralPath (Join-Path $proj 'assets'),(Join-Path $proj 'data'),$folder -Recurse -Force
$srv.Stop();$clock=[Diagnostics.Stopwatch]::StartNew();$lost=Invoke-Fill @('ccz.ccz_sprites','ccz.bands') $true
Check ($lost.Count -eq 2 -and (Get-F 'fillNote') -like '*자료실*' -and (Invoke-L 'First' $proj)) 'without a network both are lost and the scenarios can be received later';Check ($clock.ElapsedMilliseconds -lt 15000) ('no long wait without a network: '+$clock.ElapsedMilliseconds+' ms')
$form.Close();$form.Dispose()
"installer_library_check: $script:n checks passed (DPI aware $DpiAware)"
