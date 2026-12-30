# 설치기 스킨·제보·설명 사진 모의 검사 (사용자 2026-12-19). 화면은 숨긴 창을 PNG로 그려 확인하고, 네트워크로는 아무것도 보내지 않는다.
# -DpiAware 1 = 실제 EXE처럼 화면 배율(125%·150%)에 맞춰 그린다. -Send = 실제 제보 서버로 시험 제보 한 건을 보낸다(사람이 직접 지정할 때만).
param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Out,[int]$DpiAware=1,[switch]$Send)
$ErrorActionPreference='Stop'
if($DpiAware){Add-Type -Namespace Win -Name Dpi -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();';[void][Win.Dpi]::SetProcessDPIAware()}
Add-Type -AssemblyName System.Windows.Forms,System.Drawing,System.Web.Extensions,WindowsFormsIntegration
[Windows.Forms.Application]::EnableVisualStyles();[Windows.Forms.Application]::SetCompatibleTextRenderingDefault($false)
if(Test-Path -LiteralPath $Out){Remove-Item -LiteralPath $Out -Recurse -Force}
$game=Join-Path $Out 'game';[void][IO.Directory]::CreateDirectory((Join-Path $game 'AI_TacticsMod'))
[IO.File]::WriteAllText((Join-Path $game 'SAN14CE_KO.exe'),'fixture')
$script:n=0
function Check($ok,[string]$what){$script:n++;if(-not $ok){throw ('FAILED: '+$what)}}
$asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($Exe))
$any=[Reflection.BindingFlags]'Instance,Static,Public,NonPublic'
$reports=$asm.GetType('AiTacticsInstaller.Reports')
$shrinkFile=$reports.GetMethod('ShrinkFile')

# --- 사진 줄이기: 어떤 사진도 500,000바이트 미만이고 다시 열린다.
$rand=New-Object Random 7
function New-Noise([int]$w,[int]$h,[string]$path,[string]$format,[int]$block){
    $b=New-Object Drawing.Bitmap $w,$h,([Drawing.Imaging.PixelFormat]::Format24bppRgb)
    if($block -eq 1){
        $d=$b.LockBits((New-Object Drawing.Rectangle 0,0,$w,$h),'WriteOnly',$b.PixelFormat);$bytes=New-Object byte[] ($d.Stride*$h);$rand.NextBytes($bytes)
        [Runtime.InteropServices.Marshal]::Copy($bytes,0,$d.Scan0,$bytes.Length);$b.UnlockBits($d)
    } else {
        $g=[Drawing.Graphics]::FromImage($b);$g.Clear([Drawing.Color]::FromArgb(40,60,50))
        for($i=0;$i -lt 1500;$i++){$br=New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb($rand.Next(256),$rand.Next(256),$rand.Next(256)));$g.FillRectangle($br,$rand.Next($w),$rand.Next($h),$rand.Next(10,200),$rand.Next(4,60));$br.Dispose()}
        $g.Dispose()
    }
    $b.Save($path,[Drawing.Imaging.ImageFormat]::$format);$b.Dispose()
}
function Read-Shrunk([string]$path){
    $before=(Get-FileHash -LiteralPath $path).Hash
    $bytes=$shrinkFile.Invoke($null,[object[]]@($path.psobject.BaseObject))
    Check ($bytes.Length -le 490000 -and $bytes[0] -eq 0xFF -and $bytes[1] -eq 0xD8) ('JPEG under 490,000 bytes: '+$path+' '+$bytes.Length)
    Check ([Convert]::ToBase64String($bytes).Length -le 666664) 'server accepts the encoded size'
    Check ((Get-FileHash -LiteralPath $path).Hash -eq $before) 'original photo untouched'
    New-Object Drawing.Bitmap (New-Object IO.MemoryStream (,$bytes))
}
$p=Join-Path $Out 'shot4k.png';New-Noise 3840 2160 $p Png 8;$r=Read-Shrunk $p;Check ($r.Width -le 1920 -and $r.Width -ge 1200 -and [Math]::Abs($r.Width/$r.Height-16/9) -lt 0.01) '4K screenshot keeps its shape'
$p=Join-Path $Out 'noise.bmp';New-Noise 4000 3000 $p Bmp 1;$r=Read-Shrunk $p;Check ($r.Width -ge 300) 'worst noise still readable size'
$p=Join-Path $Out 'small.png';New-Noise 320 200 $p Png 8;$r=Read-Shrunk $p;Check ($r.Width -eq 320 -and $r.Height -eq 200) 'small photo is not enlarged'
$p=Join-Path $Out 'clear.png';$b=New-Object Drawing.Bitmap 300,200;$b.SetPixel(0,0,[Drawing.Color]::Red);$b.Save($p);$b.Dispose();$r=Read-Shrunk $p;Check ($r.GetPixel(150,100).R -gt 250 -and $r.GetPixel(150,100).G -gt 250) 'transparent part becomes white'
# 세로로 찍은 사진(EXIF 6 = 시계 방향 90도): 왼쪽이 빨강인 그림은 위쪽이 빨강이 된다.
$p=Join-Path $Out 'phone.jpg';$b=New-Object Drawing.Bitmap 400,200;$g=[Drawing.Graphics]::FromImage($b);$g.Clear([Drawing.Color]::Blue);$g.FillRectangle([Drawing.Brushes]::Red,0,0,200,200);$g.Dispose()
$item=[Runtime.Serialization.FormatterServices]::GetUninitializedObject([Drawing.Imaging.PropertyItem]);$item.Id=0x112;$item.Type=3;$item.Len=2;$item.Value=[byte[]](6,0);$b.SetPropertyItem($item);$b.Save($p,[Drawing.Imaging.ImageFormat]::Jpeg);$b.Dispose()
$r=Read-Shrunk $p;Check ($r.Width -eq 200 -and $r.Height -eq 400 -and $r.GetPixel(100,60).R -gt 200 -and $r.GetPixel(100,340).B -gt 200) 'phone photo stands upright';Check ($r.PropertyIdList -notcontains 0x112) 'no photo metadata is sent'
# WPF 부품은 처음 쓰일 때 프로세스를 배율 인식으로 바꾼다(설치기 EXE는 매니페스트로 처음부터 배율 인식). 100% 화면 모의에서는 깨진 파일 시험을 뺀다.
$bad=Join-Path $Out 'bad.png';[IO.File]::WriteAllText($bad,'not a picture');$threw=-not $DpiAware;if($DpiAware){try{[void]$shrinkFile.Invoke($null,[object[]]@($bad.psobject.BaseObject))}catch{$threw=$true}};Check $threw 'a broken file is refused'

# --- 창
$form=[Activator]::CreateInstance($asm.GetType('AiTacticsInstaller.MainForm'),$any,$null,[object[]]@($game.psobject.BaseObject,$game.psobject.BaseObject),$null)
$type=$form.GetType()
function Get-F([string]$name){$type.GetField($name,$any).GetValue($form)}
function Invoke-M([string]$name,[object[]]$a){$raw=New-Object object[] $a.Count;for($k=0;$k -lt $a.Count;$k++){$raw[$k]=$a[$k].psobject.BaseObject};$type.GetMethod($name,$any).Invoke($form.psobject.BaseObject,$raw)}
$form.ShowInTaskbar=$false;$form.StartPosition='Manual';$form.Location=New-Object Drawing.Point -32000,-32000;$form.Opacity=0
$form.Show();$form.WindowState='Normal';[Windows.Forms.Application]::DoEvents()
function Save-View([string]$name){
    $v=Get-F 'mediaView';$b=New-Object Drawing.Bitmap $v.Width,$v.Height;$v.DrawToBitmap($b,(New-Object Drawing.Rectangle 0,0,$v.Width,$v.Height));$b.Save((Join-Path $Out ($name+'.png')));$b.Dispose()
}
function Wait-Ui([scriptblock]$until,[int]$ms){$w=[Diagnostics.Stopwatch]::StartNew();while(-not (& $until) -and $w.ElapsedMilliseconds -lt $ms){[Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 5}}
function Save-Shot([string]$name){
    [Windows.Forms.Application]::DoEvents()
    $b=New-Object Drawing.Bitmap $form.Width,$form.Height;$form.DrawToBitmap($b,(New-Object Drawing.Rectangle 0,0,$form.Width,$form.Height));$b.Save((Join-Path $Out ($name+'.png')));$b.Dispose()
}
$resources=@($asm.GetManifestResourceNames())
$min=$form.MinimumSize;$usual=$form.Size
foreach($size in @($min,$usual)){
    $form.Size=$size;[Windows.Forms.Application]::DoEvents()
    $tabs=Get-F 'tabButtons';$last=0
    foreach($t in $tabs.Values){Check ($t.Top -ge $last -and $t.Bottom -le $t.Parent.ClientSize.Height -and $t.Right -le $t.Parent.ClientSize.Width) ('nav row visible: '+$t.Text+' at '+$size);$last=$t.Bottom}
    foreach($tab in @('편의성','맵에디터','버그 제보 · 건의','업데이트')){
        Invoke-M 'ShowTab' @($tab);[Windows.Forms.Application]::DoEvents()
        Check ((Get-F 'footer').Visible -eq ($tab -in @('편의성','맵에디터'))) ('footer only where it belongs: '+$tab)
        Save-Shot ($(if($size -eq $min){'min_'}else{'usual_'})+@{'편의성'='features';'맵에디터'='editor';'버그 제보 · 건의'='report';'업데이트'='update'}[$tab])
    }
    Invoke-M 'ShowTab' @('편의성');[Windows.Forms.Application]::DoEvents()
    $sum=(Get-F 'footer').Controls.Find('creditsSummary',$true)[0];Check ((Get-F 'footer').Bottom -le $form.ClientSize.Height -and $sum.Top -ge 0 -and $sum.Bottom -le $sum.Parent.ClientSize.Height) ('credits line inside the footer at '+$size)
    $restore=@((Get-F 'footer').Controls|Where-Object{$_ -is [Windows.Forms.FlowLayoutPanel]})
    Check ($restore[0].Right -le $restore[1].Left -or $restore[1].Right -le $restore[0].Left) ('footer buttons do not overlap at '+$size)
    Check (@($restore|ForEach-Object{$_.Controls}|Where-Object{$_.Text -eq '시나리오 폴더 열기' -and $_.Visible -and $_.Enabled}).Count -eq 1) ('the scenario folder button is always in the footer at '+$size)   # mapfix1230-10
}
# 왼쪽 줄 맞춤 (사용자 2026-12-19): 제목·상태·폴더 글자와 왼쪽 목록 글자가 단추 왼쪽 선에서 시작한다. 그림의 픽셀로 잰다.
Invoke-M 'ShowTab' @('전투');[Windows.Forms.Application]::DoEvents()
function Get-Ink($c,[int]$from,[int]$top,[int]$bottom){
    $b=New-Object Drawing.Bitmap $c.Width,$c.Height;$c.DrawToBitmap($b,(New-Object Drawing.Rectangle 0,0,$c.Width,$c.Height))
    try{for($x=$from;$x -lt $c.Width;$x++){for($y=$top;$y -lt $bottom;$y++){if($b.GetPixel($x,$y).GetBrightness() -gt 0.3){return $x}}};return -1}finally{$b.Dispose()}
}
$head=Get-F 'header';$edge=$asm.GetType('AiTacticsInstaller.Skin').GetProperty('Edge',$any).GetValue($null,$null);$ink=@{}
$ink['title']=Get-Ink $head 0 0 ((Get-F 'status').Top)
foreach($part in 'status','folder'){$l=Get-F $part;$ink[$part]=Get-Ink $head 0 $l.Top $l.Bottom}
$nav=(Get-F 'tabButtons')['편의성'];$ink['nav']=Get-Ink $nav 0 0 $nav.Height
$ink['button']=(Get-F 'updateButton').Left+(Get-F 'updateButton').Parent.Left
Write-Output ("left edges: "+(($ink.Keys|Sort-Object|ForEach-Object{$_+"="+$ink[$_]}) -join " ")+" want "+$edge)
foreach($part in $ink.Keys){Check ([Math]::Abs($ink[$part]-$edge) -le 2) ('left edge of '+$part+' '+$ink[$part]+' vs '+$edge)}
# 첫 줄의 흰 칸과 오른쪽 화면은 같은 높이에서 시작한다.
$first=(Get-F 'tabButtons')['성능'];if(-not $first){$first=@((Get-F 'tabButtons').Values)[0]}
$a=$first.PointToScreen([Drawing.Point]::Empty).Y;$b=(Get-F 'content').PointToScreen([Drawing.Point]::Empty).Y
Check ($a -eq $b) ('first tab top '+$a+' vs page top '+$b)
# 설명 사진·영상: 자료가 없는 기능에는 글자도 칸도 생기지 않는다.
$catalogType=$asm.GetType('AiTacticsInstaller.Catalog');$with=0
foreach($row in (Get-F 'rows')){
    $id=$row.Item.Id;$has=($resources -contains ('media.'+$id+'.jpg')) -or ($resources -contains ('media.'+$id+'.mp4'))
    Check (($row.Look.Text.Length -gt 0) -eq $has) ('media link only with media: '+$id);if($has){$with++}
    if(-not $has){Invoke-M 'ShowMedia' @($row.Item.psobject.BaseObject);Check (-not (Get-F 'mediaPanel').Visible) ('no panel without media: '+$id)}
}
foreach($r in $resources|Where-Object{$_ -like 'media.*'}){$id=$r.Substring(6) -replace '(\.([2-9]|1[0-9]|20))?\.(jpg|mp4)$','';Check ($null -ne $catalogType.GetMethod('ById').Invoke($null,[object[]]@($id.psobject.BaseObject))) ('media belongs to a feature: '+$id)}
$shown=@((Get-F 'rows')|Where-Object{$_.Look.Text.Length -gt 0})|Select-Object -First 1
if($shown){
    Invoke-M 'ShowTab' @($shown.Item.Tab);Invoke-M 'ShowMedia' @($shown.Item.psobject.BaseObject);Check ((Get-F 'mediaPanel').Visible) 'panel opens with media'
    for($i=0;$i -lt 30;$i++){Start-Sleep -Milliseconds 50;[Windows.Forms.Application]::DoEvents()}
    Save-View 'usual_media'
    Invoke-M 'ShowTab' @('전투');Check (-not (Get-F 'mediaPanel').Visible -and $null -eq (Get-F 'mediaFile')) 'leaving the tab closes the panel and removes the temp video'
}
# 탭 숫자: 그 탭에 보이는 줄만 센다. 다 켜면 둘이 같다 (사용자 2026-12-20 「게임성 다 설치했는데 왜 15/16으로 나오지?」).
$counted=$catalogType.GetMethod('Counted');$values=Get-F 'values';$old=@{};foreach($k in @($values.Keys)){$old[$k]=$values[$k];if($values[$k] -eq 0){$values[$k]=1}}
Invoke-M 'SyncRows' @();Invoke-M 'UpdateSummary' @()
foreach($tab in @((Get-F 'tabButtons').Keys)){
    $seenRows=@((Get-F 'rows')|Where-Object{$_.Item.Tab -eq $tab -and $counted.Invoke($null,[object[]]@($_.Item.psobject.BaseObject))}).Count
    if($seenRows){Check ((Get-F 'tabButtons')[$tab].Text.Contains("  $seenRows/$seenRows")) ('tab number = visible rows: '+(Get-F 'tabButtons')[$tab].Text+' want '+$seenRows)}
}
foreach($k in $old.Keys){$values[$k]=$old[$k]};Invoke-M 'SyncRows' @();Invoke-M 'UpdateSummary' @()
# 사진·영상 창은 「사진 보기」「영상 보기」 글자로만 열린다: 스위치·설명·줄을 눌러도 열리지 않는다. 사진을 눌러도 커지지 않는다 (사용자 2026-12-20).
$press=[Windows.Forms.Control].GetMethod('OnClick',$any);$empty=[object[]]@([EventArgs]::Empty.psobject.BaseObject)
$sync=$type.GetField('syncing',$any);$sync.SetValue($form.psobject.BaseObject,$true)   # 누른 것이 설정값에 남지 않게 (남으면 닫을 때 저장할지 묻는 창이 뜬다)
foreach($row in @((Get-F 'rows')|Where-Object{$_.Look.Text.Length -gt 0})){
    Invoke-M 'ShowTab' @($row.Item.Tab);$was=$row.Box.Checked
    foreach($c in @($row)+@($row.Controls|Where-Object{$_ -ne $row.Look})){[void]$press.Invoke($c.psobject.BaseObject,$empty)}
    Check ($null -eq (Get-F 'mediaId')) ('only the link opens the picture: '+$row.Item.Id)
    if($row.Box.Checked -ne $was){$row.Box.Checked=$was}
}
$sync.SetValue($form.psobject.BaseObject,$false);Check (-not (Get-F 'dirty')) 'the clicks of this check leave no change'
if($shown){
    Invoke-M 'ShowTab' @($shown.Item.Tab);$ask=[Windows.Forms.LinkLabel].GetMethod('OnLinkClicked',$any)
    [void]$ask.Invoke($shown.Look.psobject.BaseObject,[object[]]@((New-Object Windows.Forms.LinkLabelLinkClickedEventArgs $shown.Look.Links[0]).psobject.BaseObject))
    Check ((Get-F 'mediaId') -eq $shown.Item.Id) 'the link opens it';Wait-Ui {-not (Get-F 'mediaMoving')} 3000
    foreach($c in @((Get-F 'mediaStage').Controls|Where-Object{$_ -is [Windows.Forms.PictureBox]})){[void]$press.Invoke($c.psobject.BaseObject,$empty)}
    Check ($null -eq $type.GetMethod('Enlarge',$any) -and (Get-F 'mediaView').OwnedForms.Count -eq 0) 'a click on the picture opens no bigger window';Invoke-M 'HideMedia' @()
}
# 전투 탭 맨 위의 빨간 안내: 다른 탭에는 없고, 모든 줄보다 위에 있으며, 글이 잘리지 않는다.
foreach($tab in (Get-F 'pages').Keys){$has=@((Get-F 'pages')[$tab].Controls|Where-Object{$_.GetType().Name -eq 'CombatNotice'});Check ($has.Count -eq [int]($tab -eq '전투')) ('notice only on the combat tab: '+$tab)}
Invoke-M 'ShowTab' @('전투');[Windows.Forms.Application]::DoEvents();$page=(Get-F 'pages')['전투'];$notice=@($page.Controls|Where-Object{$_.GetType().Name -eq 'CombatNotice'})[0]
$card=@($page.Controls|Where-Object{$_ -ne $notice})[0];Check ($notice.Top -eq 0 -and $card.Top -ge $notice.Bottom) ('notice above the list: '+$notice.Bounds+' / '+$card.Bounds)
Save-Shot 'usual_combat'
if($DpiAware){foreach($l in $notice.Controls){$need=$l.GetPreferredSize((New-Object Drawing.Size $l.Width,0)).Height;Check ($l.Right -le $notice.Width -and $l.Bottom -le $notice.Height -and ($l.AutoSize -or $l.Height -ge $need)) ('notice text fits: '+$l.Bounds+' need '+$need+' in '+$notice.Size)}}   # 배율을 모르는 검사 프로세스는 글꼴을 다르게 잰다
# 여닫기: 목록 줄은 자리도 크기도 그대로이고, 투명도가 여러 장면에 걸쳐 바뀌며, 닫으면 남는 것이 없다.
if($shown){
    Invoke-M 'ShowTab' @($shown.Item.Tab);[Windows.Forms.Application]::DoEvents();$script:moved=0;$rowsNow=@((Get-F 'rows')|Where-Object{$_.Item.Tab -eq $shown.Item.Tab})
    foreach($x in $rowsNow){$x.add_Resize({$script:moved++})}
    $f0=Get-F 'mediaFrames';Invoke-M 'ShowMedia' @($shown.Item.psobject.BaseObject);Wait-Ui {-not (Get-F 'mediaMoving')} 3000;$f1=Get-F 'mediaFrames';$v=Get-F 'mediaView'
    $page=(Get-F 'content').RectangleToScreen((Get-F 'content').ClientRectangle)
    Check ($v.Opacity -eq 1 -and $page.Contains($v.Bounds)) ('media window inside the page '+$v.Bounds+' in '+$page)
    Invoke-M 'CloseMedia' @();Wait-Ui {-not $v.Visible} 3000;$f2=Get-F 'mediaFrames'
    Check (-not $v.Visible -and $null -eq (Get-F 'mediaId') -and $null -eq (Get-F 'mediaFile')) 'closing leaves nothing behind'
    Check ($script:moved -eq 0) ('list rows are not laid out again: '+$script:moved)
    # 닫기는 130 ms뿐이라 PC가 바쁘면 장면이 덜 나온다. 기준은 그대로 두고 모자랄 때만 두 번까지 다시 잰다(한 번에 끝나는 여닫기는 세 번 모두 걸린다).
    for($again=0;$again -lt 2 -and [Windows.Forms.SystemInformation]::UIEffectsEnabled -and (($f1-$f0) -lt 4 -or ($f2-$f1) -lt 3);$again++){
        Write-Output ('media frames, measured again: open '+($f1-$f0)+' close '+($f2-$f1));Start-Sleep -Milliseconds 1500
        $f0=Get-F 'mediaFrames';Invoke-M 'ShowMedia' @($shown.Item.psobject.BaseObject);Wait-Ui {-not (Get-F 'mediaMoving')} 3000;$f1=Get-F 'mediaFrames'
        Invoke-M 'CloseMedia' @();Wait-Ui {-not $v.Visible} 3000;$f2=Get-F 'mediaFrames'
    }
    if([Windows.Forms.SystemInformation]::UIEffectsEnabled){Check (($f1-$f0) -ge 4 -and ($f2-$f1) -ge 3) 'open and close in several frames'}
    Write-Output ('media frames: open '+($f1-$f0)+' close '+($f2-$f1))
    # 닫히는 도중에 다시 누르면 다시 열린다
    Invoke-M 'ShowMedia' @($shown.Item.psobject.BaseObject);Wait-Ui {-not (Get-F 'mediaMoving')} 3000;Invoke-M 'CloseMedia' @();Invoke-M 'ShowMedia' @($shown.Item.psobject.BaseObject);Wait-Ui {-not (Get-F 'mediaMoving')} 3000
    Check ($v.Visible -and $v.Opacity -eq 1) 'reopen while closing';Invoke-M 'HideMedia' @()
}
# 여러 장인 기능: 수가 맞고, 다음을 끝까지 누르면 처음으로 돌아온다. 한 장이면 넘기는 줄이 없다.
$many=@((Get-F 'rows')|Where-Object{$resources -contains ('media.'+$_.Item.Id+'.2.jpg')})
foreach($row in $many){
    $count=@($resources|Where-Object{$_ -match ('^media\.'+[regex]::Escape($row.Item.Id)+'(\.([2-9]|1[0-9]|20))?\.jpg$')}).Count
    Invoke-M 'ShowTab' @($row.Item.Tab);Invoke-M 'ShowMedia' @($row.Item.psobject.BaseObject)
    Check ((Get-F 'mediaTurn').Visible -and $row.Look.Text.EndsWith('('+$count+')')) ('turn bar and count: '+$row.Item.Id)
    for($i=1;$i -le $count;$i++){Check ((Get-F 'mediaCount').Text -eq ("$i / $count") -and (Get-F 'mediaStage').Controls.Count -ge 1) ('piece '+$i+' of '+$row.Item.Id);if($i -eq 2){Save-View ('usual_media_'+$row.Item.Key)};Invoke-M 'TurnMedia' @(1)}
    Check ((Get-F 'mediaIndex') -eq 0) 'turning wraps to the first';Invoke-M 'HideMedia' @()
}
$one=@((Get-F 'rows')|Where-Object{$_.Look.Text -and -not $_.Look.Text.EndsWith(')')})|Select-Object -First 1
if($one){Invoke-M 'ShowTab' @($one.Item.Tab);Invoke-M 'ShowMedia' @($one.Item.psobject.BaseObject);Check (-not (Get-F 'mediaTurn').Visible) 'no turn bar for one piece';Invoke-M 'HideMedia' @()}
# 영상이 실제로 흐르는지 본다. 재생 부품이 없는 PC에서는 사진으로 바뀌는 것이 맞다.
$film=@((Get-F 'rows')|Where-Object{$resources -contains ('media.'+$_.Item.Id+'.mp4')})|Select-Object -First 1;$video='none'
if($film -and $DpiAware){
    Invoke-M 'ShowTab' @($film.Item.Tab);Invoke-M 'ShowMedia' @($film.Item.psobject.BaseObject);$seen=@{}
    for($i=0;$i -lt 60;$i++){Start-Sleep -Milliseconds 50;[Windows.Forms.Application]::DoEvents();$c=(Get-F 'mediaStage').Controls[0];if($c -is [Windows.Forms.Integration.ElementHost]){$seen[[string]$c.Child.Position]=1}}
    if($c -is [Windows.Forms.Integration.ElementHost]){
        $k=$(([Drawing.Graphics]::FromHwnd([IntPtr]::Zero)).DpiX)/96;$e=$c.Child;$w=$e.ActualWidth*$k
        Check ([Math]::Abs($w-$c.Width) -lt 3 -and $e.NaturalVideoWidth -gt 0 -and $e.ActualHeight -gt 0) ('video fills the panel width: '+$w+' of '+$c.Width)
    }
    $video=if($c -is [Windows.Forms.PictureBox]){'photo_fallback'}elseif($seen.Count -gt 2){'playing'}else{'stuck'}
    Check ($video -ne 'stuck') 'video plays or falls back to the photo'
    Invoke-M 'HideMedia' @()
}
# 제보 화면
Invoke-M 'ShowTab' @('버그 제보 · 건의')
Check ((Invoke-M 'ReportProblem' @()) -eq '제목을 적어 주세요.') 'title required'
(Get-F 'reportTitle').Text='시험 "제목"';(Get-F 'reportText').Text='짧음';Check ((Invoke-M 'ReportProblem' @()) -like '*자세히*') 'details required'
(Get-F 'reportText').Text="설치기 검사에서 만든 글입니다.`r`n두 번째 줄";Check ($null -eq (Invoke-M 'ReportProblem' @())) 'complete report'
$files=[string[]]@(@('shot4k.png','small.png','phone.jpg')+@('bad.png')*$DpiAware|ForEach-Object{Join-Path $Out $_})
$type.GetMethod('AddPhotoFiles',$any).Invoke($form.psobject.BaseObject,[object[]]@(,$files))
Check ((Get-F 'photos').Count -eq 3 -and (-not $DpiAware -or (Get-F 'reportMessage').Text -like '*bad.png*')) 'three photos kept, the broken one is named'
$body=(New-Object Web.Script.Serialization.JavaScriptSerializer).DeserializeObject((Invoke-M 'ReportBody' @()))
Check ($body['kind'] -eq 'bug' -and $body['title'] -eq '시험 "제목"' -and $body['images'] -eq 3 -and $body['info'].Contains('모드 버전')) 'report fields'
Check (-not $body['info'].Contains($env:USERNAME) -and -not $body['info'].Contains(':\')) 'no folder path or user name is sent'
Check ([Text.Encoding]::UTF8.GetByteCount($body['info']) -lt 30000) 'info fits the server limit'
# 함께 설치된 다른 모드 (사용자 2026-12-20): 통합패치 번호, 다른 모드 DLL. 우리 DLL·원작 DLL·폴더 경로는 적지 않는다.
Check ($body['info'].Contains('다른 모드 파일: 없음') -and -not $body['info'].Contains('통합패치:')) 'nothing else installed'
foreach($f in 'SAN14_Chat.dll','SAN14_Layout.dll','SAN14F_info.dll','steam_api64.dll','dinput8.dll','version.dll','SAN14Mods\Ext\SAN14_Population.dll','AI_TacticsMod\build\input_package\dinput8.dll'){$q=Join-Path $game $f;[void][IO.Directory]::CreateDirectory((Split-Path -Parent $q));[IO.File]::WriteAllText($q,'same')}
$q=Join-Path $game '.san14ce_compat_r3\state.xml';[void][IO.Directory]::CreateDirectory((Split-Path -Parent $q))
[IO.File]::WriteAllText($q,'<SAN14Compat version="7" installer="R43.57"><Selected><Feature id="4" enabled="true" /><Feature id="5" enabled="false" /><Feature id="27" enabled="true" /></Selected><Files /></SAN14Compat>')
$project=$type.GetField('project',$any).GetValue($form);$info=Invoke-M 'ReportInfo' @()
Check ($info.Contains('통합패치: R43.57, 켠 번호 4, 27')) ('patch numbers: '+$info)
foreach($f in 'SAN14_Chat.dll (','version.dll (','SAN14Mods\Ext\SAN14_Population.dll ('){Check ($info.Contains('- '+$f)) ('listed: '+$f)}
foreach($f in 'SAN14_Layout.dll','SAN14F_info.dll','steam_api64.dll','dinput8.dll',$game){Check (-not $info.Contains($f)) ('not listed: '+$f)}
[IO.File]::WriteAllText((Join-Path $game 'dinput8.dll'),'another loader');Check ((Invoke-M 'ReportInfo' @()).Contains('dinput8.dll (') -and (Invoke-M 'ReportInfo' @()).Contains('AI 모드의 파일이 아님')) 'a replaced loader is named'
[IO.File]::WriteAllText($q,'broken');Check ((Invoke-M 'ReportInfo' @()).Contains('다른 모드 파일:')) 'a broken record stops nothing'
# 모드의 실패 기록 (report1220-13): 우리 모양의 최근 줄만, 경로가 든 줄·오래된 줄은 보내지 않는다.
Check ($info.Contains('실패 기록: 없음')) 'no failure note'
$noteFile=Join-Path $project 'data\fail_notes.txt';[void][IO.Directory]::CreateDirectory((Split-Path -Parent $noteFile));$noteAt=(Get-Date).AddHours(-1).ToString('yyyy-MM-dd HH:mm:ss')
[IO.File]::WriteAllText($noteFile,"2020-01-01 00:00:00 old.line n=1`r`n$noteAt bad.line C:\Users\<user>\x`r`nhello`r`n$noteAt route_display.device step=4 hr=887A0005 device=887A0006 n=1`r`n$noteAt domestic_panel why=1 made=0 pane2=0 nodes=0`r`n")
$info=Invoke-M 'ReportInfo' @()
Check ($info.Contains('- '+$noteAt+' route_display.device step=4 hr=887A0005 device=887A0006 n=1') -and $info.Contains('domestic_panel why=1')) ('failure notes sent: '+$info)
Check (-not $info.Contains('old.line') -and -not $info.Contains('someone') -and -not $info.Contains('hello')) 'old lines, paths and foreign text are left out'
[IO.File]::WriteAllText($noteFile,((1..60 | ForEach-Object {"$noteAt many.line n=$_"}) -join "`r`n"));$info=Invoke-M 'ReportInfo' @()
Check ($info.Contains('n=60') -and $info.Contains('n=41') -and -not $info.Contains('n=40')) 'the last 20 lines only'
# 마지막 실행의 시작 상태 (report1222-10): 없으면 없다고, 있으면 우리 모양의 줄만.
Check ($info.Contains('마지막 실행의 시작 상태: 기록 없음')) 'no start record'
[IO.File]::WriteAllText((Join-Path $project 'data\start_state.txt'),"$noteAt start`r`nlayout loaded=1 ready=1`r`nhook ccz_title in=4 refused=1 yielded=0 waiting=0 why=1 at=4EAC33`r`nload C:\Users\<user>\x failed`r`nHELLO`r`n")
$info=Invoke-M 'ReportInfo' @()
Check ($info.Contains('- '+$noteAt+' start') -and $info.Contains('- hook ccz_title in=4 refused=1 yielded=0 waiting=0 why=1 at=4EAC33') -and -not $info.Contains('someone') -and -not $info.Contains('HELLO')) ('start record sent: '+$info)
Save-Shot 'usual_report_filled'
foreach($b in (Get-F 'sendButton'),(Get-F 'saveButton')){Check ($b.Visible -and $b.Right -le $b.Parent.ClientSize.Width) 'send/save inside the page'}
$zip=Join-Path $Out 'saved.zip';Invoke-M 'WriteReport' @($zip);Add-Type -AssemblyName System.IO.Compression.FileSystem
$z=[IO.Compression.ZipFile]::OpenRead($zip);Check ($z.Entries.Count -eq 4) 'saved report holds the text and three photos';$z.Dispose()
$type.GetMethod('AddPhotoFiles',$any).Invoke($form.psobject.BaseObject,[object[]]@(,[string[]]@($files[0],$files[1])));Check ((Get-F 'photos').Count -eq 4) 'at most four photos'
if($Send){
    (Get-F 'reportTitle').Text='[시험] 설치기에서 보낸 제보'
    $text=Invoke-M 'ReportBody' @();$list=$type.GetField('photos',$any).GetValue($form)
    $a=New-Object object[] 3;$a[0]=$text.psobject.BaseObject;$a[1]=$list.psobject.BaseObject;$a[2]=0;$number=$reports.GetMethod('Send').Invoke($null,$a);Write-Output ('sent report '+$number+', lost photos '+$a[2])
}
# 설치 상태에 따라 낙양 그림이 바뀐다.
$header=Get-F 'header';Check (-not $header.Lit) 'not installed = unlit city'
$header.SetInstalled($true,$false);Check $header.Lit 'installed = lit city';Invoke-M 'ShowTab' @('전투');Save-Shot 'usual_installed'
$form.Close();$form.Dispose()
'{"status":"installer_report_check_passed","checks":'+$script:n+',"dpi_aware":'+$DpiAware+',"features_with_media":'+$with+',"video":"'+$video+'","network":'+$(if($Send){'true'}else{'false'})+'}'
