# 의용병 무리 초상화 자산 만들기 (사용자 2026-12-09 「조조전 2D 쓰지말고 이 부대초상화를 쓰도록해」, docs/NEUTRAL_BANDITS.md 25절).
# 입력: 무리 종류마다 그림 한 장 band_NN_*.png (NN = ccz_band_kinds.h 종류 1~28, 정사각형 아무 크기).
# 출력: assets/ccz/band_portraits.bin + .json(sha256). 묶음 = "BPOR" v1, 항목 {종류, 얼굴 종류 9/10/11, 위치, 길이},
# 항목 하나 = 원작 0005 얼굴 항목과 같은 zp1(조각 262144, 조각마다 u32 길이 + zlib, 줄지 않는 앞 조각은 원본 그대로) 안의
# GT1G0600 BC3 텍스처 한 장(머리 56바이트 = ccz_portrait::header). 크기: 종류 10 = 512x512, 11 = 1024x1024 전체,
# 9 = 2048x1024 가운데 1024x1024(양옆 투명; 지금 조조전 그림 초상화와 같은 배치). 가장자리 6%는 알파로 흐리게.
# 사용: powershell -NoProfile -File tools/band_portraits_build.ps1 -Source <그림 폴더> [-Out assets/ccz/band_portraits.bin]
param([Parameter(Mandatory=$true)][string]$Source,[string]$Out)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if(-not $Out){$Out=Join-Path $root 'assets\ccz\band_portraits.bin'}
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;using System.IO;using System.IO.Compression;using System.Drawing;using System.Drawing.Imaging;using System.Collections.Generic;
public static class BandPortrait {
  const int Chunk=262144,ZpHead=2048,Align=128;
  static void Put32(byte[] b,int at,uint v){b[at]=(byte)v;b[at+1]=(byte)(v>>8);b[at+2]=(byte)(v>>16);b[at+3]=(byte)(v>>24);}
  static int Log2(int v){int r=0;while((1<<r)<v)++r;return r;}
  // pixels of src scaled to cw x ch, placed at (ox,oy) in a w x h BGRA canvas (transparent elsewhere), edge fade on the picture
  public static byte[] Canvas(Bitmap src,int w,int h,int ox,int oy,int cw,int ch){
    var bmp=new Bitmap(w,h,PixelFormat.Format32bppArgb);
    using(var g=Graphics.FromImage(bmp)){g.Clear(Color.Transparent);g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
      g.PixelOffsetMode=System.Drawing.Drawing2D.PixelOffsetMode.HighQuality;g.DrawImage(src,new Rectangle(ox,oy,cw,ch));}
    var d=bmp.LockBits(new Rectangle(0,0,w,h),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);
    var px=new byte[w*h*4];System.Runtime.InteropServices.Marshal.Copy(d.Scan0,px,0,px.Length);bmp.UnlockBits(d);bmp.Dispose();
    int fade=Math.Max(4,cw*6/100);
    for(int y=oy;y<oy+ch;++y)for(int x=ox;x<ox+cw;++x){
      int e=Math.Min(Math.Min(x-ox,ox+cw-1-x),Math.Min(y-oy,oy+ch-1-y));if(e>=fade)continue;
      int i=(y*w+x)*4+3;px[i]=(byte)(px[i]*(e+1)/(fade+1));}
    return px;
  }
  static ushort C565(int r,int g,int b){return (ushort)(((r*31+127)/255)<<11|((g*63+127)/255)<<5|((b*31+127)/255));}
  static void Rgb(ushort c,out int r,out int g,out int b){r=(c>>11&31)*255/31;g=(c>>5&63)*255/63;b=(c&31)*255/31;}
  // BC3: alpha block (8 interpolated) + colour block (4 colours, bounding box with 1/16 inset)
  public static byte[] Bc3(byte[] px,int w,int h){
    var o=new byte[w*h];int at=0;var r=new int[16];var g=new int[16];var b=new int[16];var a=new int[16];
    for(int by=0;by<h;by+=4)for(int bx=0;bx<w;bx+=4){
      int amin=255,amax=0;int rn=255,gn=255,bn=255,rx=0,gx=0,bxm=0;
      for(int i=0;i<16;++i){int p=((by+i/4)*w+bx+i%4)*4;b[i]=px[p];g[i]=px[p+1];r[i]=px[p+2];a[i]=px[p+3];
        amin=Math.Min(amin,a[i]);amax=Math.Max(amax,a[i]);
        if(a[i]>0){rn=Math.Min(rn,r[i]);gn=Math.Min(gn,g[i]);bn=Math.Min(bn,b[i]);rx=Math.Max(rx,r[i]);gx=Math.Max(gx,g[i]);bxm=Math.Max(bxm,b[i]);}}
      // alpha
      o[at]=(byte)amax;o[at+1]=(byte)amin;ulong ai=0;
      if(amax!=amin){var pal=new int[8];pal[0]=amax;pal[1]=amin;for(int k=1;k<7;++k)pal[k+1]=((7-k)*amax+k*amin)/7;
        for(int i=0;i<16;++i){int best=0,bd=999;for(int k=0;k<8;++k){int dd=Math.Abs(pal[k]-a[i]);if(dd<bd){bd=dd;best=k;}}ai|=(ulong)best<<(3*i);}}
      for(int k=0;k<6;++k)o[at+2+k]=(byte)(ai>>(8*k));
      // colour
      if(rx<rn){rn=rx=gn=gx=bn=bxm=0;}
      int ir=(rx-rn)>>4,ig=(gx-gn)>>4,ib=(bxm-bn)>>4;
      ushort c0=C565(rx-ir,gx-ig,bxm-ib),c1=C565(rn+ir,gn+ig,bn+ib);uint ci=0;
      if(c0<c1){ushort t=c0;c0=c1;c1=t;}
      if(c0!=c1){int r0,g0,b0,r1,g1,b1;Rgb(c0,out r0,out g0,out b0);Rgb(c1,out r1,out g1,out b1);
        var cr=new int[]{r0,r1,(2*r0+r1)/3,(r0+2*r1)/3};var cg=new int[]{g0,g1,(2*g0+g1)/3,(g0+2*g1)/3};var cb=new int[]{b0,b1,(2*b0+b1)/3,(b0+2*b1)/3};
        for(int i=0;i<16;++i){int best=0,bd=int.MaxValue;for(int k=0;k<4;++k){int dr=cr[k]-r[i],dg=cg[k]-g[i],db=cb[k]-b[i];int dd=dr*dr*3+dg*dg*4+db*db*2;if(dd<bd){bd=dd;best=k;}}ci|=(uint)best<<(2*i);}}
      o[at+8]=(byte)c0;o[at+9]=(byte)(c0>>8);o[at+10]=(byte)c1;o[at+11]=(byte)(c1>>8);
      o[at+12]=(byte)ci;o[at+13]=(byte)(ci>>8);o[at+14]=(byte)(ci>>16);o[at+15]=(byte)(ci>>24);at+=16;}
    return o;
  }
  public static byte[] Texture(byte[] bc3,int w,int h){   // GT1G0600 head = ccz_portrait::header
    var t=new byte[56+bc3.Length];System.Text.Encoding.ASCII.GetBytes("GT1G0600").CopyTo(t,0);
    Put32(t,8,(uint)t.Length);Put32(t,12,32);Put32(t,16,1);Put32(t,20,10);Put32(t,32,4);
    var tail=new byte[]{16,91,0,0,0,16,33,16,12,0,0,0,0,0,0,0,0,0,0,1};tail.CopyTo(t,36);t[38]=(byte)(Log2(w)|(Log2(h)<<4));
    Buffer.BlockCopy(bc3,0,t,56,bc3.Length);return t;
  }
  static byte[] Zlib(byte[] d,int off,int len){
    var ms=new MemoryStream();ms.WriteByte(0x78);ms.WriteByte(0xDA);
    using(var z=new DeflateStream(ms,CompressionLevel.Optimal,true))z.Write(d,off,len);
    uint a=1,b=0;for(int i=off;i<off+len;++i){a=(a+d[i])%65521;b=(b+a)%65521;}uint ad=(b<<16)|a;
    ms.WriteByte((byte)(ad>>24));ms.WriteByte((byte)(ad>>16));ms.WriteByte((byte)(ad>>8));ms.WriteByte((byte)ad);return ms.ToArray();
  }
  public static byte[] Zp1(byte[] raw){   // 30AB30 rules: a chunk before the last is raw when its size entry >= 262144, else u32 length + zlib
    int n=(raw.Length+Chunk-1)/Chunk;var body=new MemoryStream();var sizes=new uint[n];
    body.Write(new byte[ZpHead],0,ZpHead);
    for(int i=0;i<n;++i){int off=i*Chunk,len=Math.Min(Chunk,raw.Length-off);var z=Zlib(raw,off,len);
      if(i+1<n && z.Length+4>=Chunk){body.Write(raw,off,len);sizes[i]=(uint)len;}
      else{var l=new byte[4];Put32(l,0,(uint)z.Length);body.Write(l,0,4);body.Write(z,0,z.Length);sizes[i]=(uint)(z.Length+4);}
      while(body.Length%Align!=0)body.WriteByte(0);}
    var o=body.ToArray();System.Text.Encoding.ASCII.GetBytes("zp1").CopyTo(o,0);o[3]=0;
    Put32(o,4,(uint)raw.Length);Put32(o,8,Chunk);Put32(o,12,(uint)n);for(int i=0;i<n;++i)Put32(o,16+4*i,sizes[i]);return o;
  }
  public static byte[] Entry(Bitmap src,int faceKind){
    int w=faceKind==9?2048:faceKind==11?1024:512,h=faceKind==9?1024:w,side=faceKind==10?512:1024;
    var px=Canvas(src,w,h,(w-side)/2,(h-side)/2,side,side);return Zp1(Texture(Bc3(px,w,h),w,h));
  }
}
'@
$files=@{}
foreach($f in Get-ChildItem $Source -Filter 'band_*.png'){ if($f.Name -match '^band_(\d\d)'){ $k=[int]$matches[1]; if($k -ge 1 -and $k -le 28){ if($files.ContainsKey($k)){throw "kind $k twice: $($files[$k].Name), $($f.Name)"}; $files[$k]=$f } } }
$missing=@(1..28 | Where-Object { -not $files.ContainsKey($_) }); if($missing){throw "missing kinds: $($missing -join ',')"}
$entries=New-Object System.Collections.Generic.List[object]; $blobs=New-Object System.Collections.Generic.List[byte[]]
foreach($k in 1..28){
  $img=[System.Drawing.Bitmap]::FromFile($files[$k].FullName)
  try{ foreach($fk in 9,10,11){ $b=[BandPortrait]::Entry($img,$fk); $entries.Add(@($k,$fk)); $blobs.Add($b) } } finally { $img.Dispose() }
  Write-Host ("kind {0,2} {1}" -f $k,$files[$k].Name)
}
$count=$entries.Count; $table=16; $pos=$table+16*$count
$ms=New-Object System.IO.MemoryStream; $bw=New-Object System.IO.BinaryWriter $ms
$bw.Write([byte[]][char[]]'BPOR'); $bw.Write([uint32]1); $bw.Write([uint32]$count); $bw.Write([uint32]$table)
for($i=0;$i -lt $count;$i++){ $bw.Write([uint32]$entries[$i][0]); $bw.Write([uint32]$entries[$i][1]); $bw.Write([uint32]$pos); $bw.Write([uint32]$blobs[$i].Length); $pos+=$blobs[$i].Length }
foreach($b in $blobs){ $bw.Write($b) }
$bw.Flush(); New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null; [IO.File]::WriteAllBytes($Out,$ms.ToArray())
$sha=(Get-FileHash $Out -Algorithm SHA256).Hash.ToLower()
$meta=[ordered]@{format='BPOR v1';entries=$count;bytes=(Get-Item $Out).Length;sha256=$sha;sources=[ordered]@{}}
foreach($k in 1..28){ $meta.sources["$k"]=[ordered]@{file=$files[$k].Name;sha256=(Get-FileHash $files[$k].FullName -Algorithm SHA256).Hash.ToLower()} }
($meta | ConvertTo-Json -Depth 4) | Set-Content ([IO.Path]::ChangeExtension($Out,'.json')) -Encoding utf8
Write-Host ("written {0} ({1:N1} MB, {2} entries) sha256 {3}" -f $Out,((Get-Item $Out).Length/1MB),$count,$sha)
