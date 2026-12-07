#!/usr/bin/perl
# Post-build step for the Font-Installer (pcgeos-1-sdk-v2, ensemble12),
# put together from GeoZeit 1.3 (menus, tool bar, dialogs, help window,
# icon) and GWTEST 1.1 (PrintControl of the spool library):
#  * Datei: own group (Oeffnen..., Installieren..., Loeschen...) and the
#    PrintControl (Drucken...); Motif merges both and adds Verlassen
#  * Datei also has "Info ueber Font-Installer"
#  * Hilfe: "Hilfe zum Font-Installer" (real dialog with a formatted
#    GenTextDisplay, Schliessen = ESC)
#  * tool bar (real GenTriggers): Oeffnen, Installieren, Loeschen, Hilfe, Info
#  * question dialog (GenSummons) with Ja / Nein (Nein = ESC)
#  * info dialog as BeispielApp 2.4 / Translator: GenView drawn by the
#    process (name, version, JME logo, copyright), OK = Enter or ESC
#  * open dialog: the GeoWorks file selector (as the PDF-Betrachter)
#  * application icon (moniker list + six bitmap resources)
# usage: postbuild.pl in.geo out.geo icon_dir width height [de|en]
# The chunk handles below must match src/dialog.inc and src/print.inc.
use strict; use warnings;
use lib (($ENV{SDK} || "../pcgeos-1-sdk-v2") . "/tools/lib");
use PCGEOS::Geos1::Format qw(from_bytes);
use PCGEOS::Geos1::Writer qw(build_geode);
use PCGEOS::Ensemble12::Objects qw(object_block text_moniker SAME_BLOCK);
my ($in,$out,$dir,$w,$h,$lang)=@ARGV; die "usage\n" unless $h;
my $EN=($lang//'de') eq 'en'; sub T {$EN ? $_[1] : $_[0]}
sub slurp {open my $f,'<:raw',$_[0] or die "$_[0]: $!"; local $/; <$f>}
sub set16 {my ($r,$at,$v)=@_; substr($$r,$at,2)=pack('v',$v)}
sub base {my ($ord,%o)=@_; pack('v14',0x3000,$ord,0,8,0,0,@{$o{sibling}//[0,0]},@{$o{child}//[0,0]},$o{moniker}//0,$o{accel}//0,$o{hints}//0,$o{states}//0xc000)}
sub moniker {my ($text,$mn)=@_; pack('vvCC',1,0,0,$mn//0xff).$text."\0"}
my $g=from_bytes(slurp($in),$in);
my @res=map {{data=>$_->{data},flags=>$_->{flags},relocations=>[map {[$_->{info},$_->{extra},$_->{offset}]} @{$_->{relocations}}]}} @{$g->{resources}};
die "expected the 5 ensemble12 resources\n" unless @res==5;
my $nm=ord(substr($res[1]{data},0x46,1));
die "too many methods ($nm): method table would overlap the variables at 0xAC\n" if 0x52+6*$nm>0xAC;
my $title=$g->{long_name}; my $token=pack('H*',substr($g->{token_hex},0,8));

# ---- interface block as the SDK builds it (checked) ----
my ($primary_h,$title_h,$view_h,$app_h)=(0x24,0x26,0x28,0x24);
my $primary=base(88,sibling=>[$app_h|1,0x1004],child=>[$view_h,SAME_BLOCK],moniker=>$title_h)."\0" x 5;
set16(\$primary,0x1c,0x22); set16(\$primary,0x1e,0x80);
my $mkview=sub {my $sib=shift; my $v=base(75,sibling=>$sib); $v.="\0" x (71-length($v));
  my %f=(0x20=>1,0x24=>1,0x2a=>15,0x2e=>0x8000,0x32=>$w,0x34=>$h,0x36=>$w,0x38=>$h,0x3a=>10,0x3c=>10,0x3e=>20,0x40=>15,0x44=>0x1000);
  set16(\$v,$_,$f{$_}) for keys %f; substr($v,0x46,1)=pack('C',1); $v};
my $check=object_block(3,{$primary_h=>[$primary,3],$title_h=>[text_moniker($title),2],$view_h=>[$mkview->([$primary_h|1,SAME_BLOCK]),7]},6);
die "interface block differs from the SDK build - layout assumption broken\n" unless $check eq $res[3]{data};

# ---- chunk handles ----
# GEOS 1 character set: 0x85 = O-umlaut, 0x9a = o-umlaut, 0xc9 = ellipsis,
# 0x9f = u-umlaut, 0xa7 = sharp s
my $next=0x2a; my $alloc=sub {my $hh=$next; $next+=2; $hh};
my ($fm,$fm_m,$fm_hints)=map {$alloc->()} 1..3;
my @fitems=([T("\x85ffnen\xc9","Open\xc9"),0x0c00],[T("Installieren\xc9","Install\xc9"),0x0c01],[T("L\x9aschen\xc9","Delete\xc9"),0x0c03]);
my @fh=map {[$alloc->(),$alloc->()]} @fitems;
$alloc->(); $alloc->();                                  # 0x3c, 0x3e spare
my ($pc_h,$pc_hints,$pc_x)=map {$alloc->()} 1..3;
die "PrintControl chunk moved: update PC_CHUNK\n" unless $pc_h==0x40;
my ($hm,$hm_m,$hm_hints,$ht,$ht_m)=map {$alloc->()} 1..5;
my %H; $H{$_}=$alloc->() for qw(dlgh text texth txt crun cel prun pel bar barh up upm dn dnm cl clm);
my ($it,$it_m)=map {$alloc->()} 1..2;
my $vh=$alloc->();
my ($tb,$tb_hints)=map {$alloc->()} 1..2;
my @tools=([T("\x85ffnen\xc9","Open\xc9"),0x0c00,'proc'],[T("Installieren\xc9","Install\xc9"),0x0c01,'proc'],[T("L\x9aschen\xc9","Delete\xc9"),0x0c03,'proc'],
           [T('Hilfe','Help'),$ht,'dlg'],['Info',0x0c05,'proc']);
my @tbh=map {[$alloc->(),$alloc->()]} @tools;
my %D; $D{$_}=$alloc->() for qw(grp dlg dlgm dlgh prompt bar barh ok okm okh can canm);
my %I; $I{$_}=$alloc->() for qw(dlg dlg_m dlg_h view bar bar_h ok ok_m ok_h);
my %O; $O{$_}=$alloc->() for qw(dlg glyph glyph_m dlg_h fs fs_h bar bar_h open open_m open_h cancel cancel_m);
# the app needs these numbers (src/dialog.inc, src/info.inc, src/opendlg.inc)
my %want=(D_DLG=>$D{dlg},D_PROMPT=>$D{prompt},D_INFO=>$I{dlg},OD_DLG=>$O{dlg},OD_FS=>$O{fs},OD_OPEN=>$O{open});
for my $k (sort keys %want) {
  my $src=join '',map {slurp($_)} glob('src/*.inc');   # same numbers in both languages
  my ($v)=$src=~/%define\s+$k\s+(0x[0-9A-Fa-f]+)/ or die "$k not defined in src\n";
  die sprintf("%s: src has %s, postbuild builds 0x%X\n",$k,$v,$want{$k}) unless hex($v)==$want{$k};
}
my $last=$next-2;

my %chunks=($primary_h=>[$primary,3],$title_h=>[text_moniker($title),2]);
# primary: tool bar first, then the view
{ my $p=$primary; set16(\$p,0x10,$tb); set16(\$p,0x12,SAME_BLOCK); $chunks{$primary_h}[0]=$p; }
$chunks{$view_h}=[$mkview->([$fm,SAME_BLOCK]),7];
{ my $v=$chunks{$view_h}[0]; set16(\$v,0x36,10000); set16(\$v,0x38,10000); set16(\$v,0x18,$vh); $chunks{$view_h}[0]=$v; }
$chunks{$vh}=[pack('v4',0x4015,4,0x4014,4),2];

# Datei group (hint 0x4047 = belongs to the file menu)
$chunks{$fm}=[base(80,sibling=>[$pc_h,SAME_BLOCK],child=>[$fh[0][0],SAME_BLOCK],hints=>$fm_hints).pack('C',2),3];
$chunks{$fm_m}=["\0",2]; $chunks{$fm_hints}=[pack('v8',0x4005,4,0x4047,4,0x4006,4,0x4007,4),2];
for my $i (0..$#fitems) {
  my ($label,$msg)=@{$fitems[$i]}; my ($th,$mh)=@{$fh[$i]};
  my $sib=$i<$#fitems ? [$fh[$i+1][0],SAME_BLOCK] : [$it,SAME_BLOCK];   # last: Info
  $chunks{$th}=[base(68,sibling=>$sib,moniker=>$mh,states=>0xc004).pack('vvv',0,0x1000,$msg),7];
  $chunks{$mh}=[moniker($label,0),2];
}
# PrintControl as in GWTEST (class from import 1 = spool, "Drucken..." with
# dialog); it sends 0x0c02 with the GString and asks 0x0259 for the name
my $pc=pack('v5',0x3001,1,0,0x0a,0x1f).pack('v10',0,0,$hm,SAME_BLOCK,0,0,0,0,$pc_hints,0xc000).pack('C',2)
      .pack("v20",0,0,0x2c,1,1,0,0x7fff,0,0x240,0x2d0,0,0,0,0,0x0c02,1,0,0x1000,0,0x1000);
die "PrintControl size\n" unless length($pc)==71;
$chunks{$pc_h}=[$pc,3]; $chunks{$pc_hints}=[pack('v8',0x4005,4,0x4047,4,0x4006,4,0x4007,4),2];
$chunks{$pc_x}=["\0",2];

# Hilfe menu with two dialogs that open themselves
$chunks{$hm}=[base(80,sibling=>[$D{grp},SAME_BLOCK],child=>[$ht,SAME_BLOCK],moniker=>$hm_m,hints=>$hm_hints).pack('C',2),3];
$chunks{$hm_m}=[moniker(T('Hilfe','Help'),0),2]; $chunks{$hm_hints}=[pack('vv',0x4005,4),2];
# help dialog, built like the help of "Nacht der Amateure" (as in GeoZeit)
$chunks{$ht}=[base(80,sibling=>[$hm|1,SAME_BLOCK],child=>[$H{text},SAME_BLOCK],moniker=>$ht_m,hints=>$H{dlgh}).pack('C',0x42),3];
$chunks{$ht_m}=[moniker(T('Hilfe zum Font-Installer','Font Installer Help'),0),2];
$chunks{$H{dlgh}}=[pack('v8',0x4041,0x10,0x10c7,0x1081,0,0,0x8300,0x8300),2];
$chunks{$H{text}}=[base(85,sibling=>[$H{bar},SAME_BLOCK],hints=>$H{texth}).pack('v10',$H{txt},$H{crun},$H{prun},0,0,0x00c2,0xffff,0,0x01c0,16).pack('CC',0x22,0xc2),3];
$chunks{$H{texth}}=[pack('v4',0x4200,8,0x600f,0),2];
$chunks{$H{$_}}=[slurp("out/help_$_.bin"),2] for qw(txt crun cel prun pel);
$chunks{$H{bar}}=[base(80,sibling=>[$ht|1,SAME_BLOCK],child=>[$H{up},SAME_BLOCK],hints=>$H{barh}).pack('C',0x82),3];
$chunks{$H{barh}}=[pack('vv',0x4042,4),2];
$chunks{$H{up}}=[base(68,sibling=>[$H{dn},SAME_BLOCK],moniker=>$H{upm}).pack('vvv',$H{text},SAME_BLOCK,0x226b),3];
$chunks{$H{upm}}=[moniker(T('Seite hoch','Page up'),0xff),2];
$chunks{$H{dn}}=[base(68,sibling=>[$H{cl},SAME_BLOCK],moniker=>$H{dnm}).pack('vvv',$H{text},SAME_BLOCK,0x226c),3];
$chunks{$H{dnm}}=[moniker(T('Seite runter','Page down'),0xff),2];
$chunks{$H{cl}}=[base(68,sibling=>[$H{bar}|1,SAME_BLOCK],moniker=>$H{clm},accel=>0x0f1b,states=>0xc080).pack('vvv',0,0,0),3];
$chunks{$H{clm}}=[moniker(T("Schlie\xa7en","Close"),0xfe),2];   # 0xFE = cancel moniker: ESC closes
# "Info ueber Font-Installer" as the last item of our Datei group (as in the
# Translator): trigger to the process (0x0C05)
$chunks{$it}=[base(68,sibling=>[$fm|1,SAME_BLOCK],moniker=>$it_m,states=>0xc004).pack('vvv',0,0x1000,0x0c05),7];
$chunks{$it_m}=[moniker(T("Info \x9fber Font-Installer","About Font Installer"),0xff),2];

# tool bar above the view (hint 0x402B: side by side, as in GeoZeit)
$chunks{$tb}=[base(80,sibling=>[$view_h,SAME_BLOCK],child=>[$tbh[0][0],SAME_BLOCK],hints=>$tb_hints).pack('C',2),3];
$chunks{$tb_hints}=[pack('vv',0x402b,4),2];
for my $i (0..$#tools) {
  my ($label,$target,$kind)=@{$tools[$i]}; my ($th,$mh)=@{$tbh[$i]};
  my $sib=$i<$#tools ? [$tbh[$i+1][0],SAME_BLOCK] : [$tb|1,SAME_BLOCK];
  if ($kind eq 'proc') {
    $chunks{$th}=[base(68,sibling=>$sib,moniker=>$mh,states=>0xc004).pack('vvv',0,0x1000,$target),7];
  } else {   # opens the dialog itself (0x4197 = initiate, as dialog.inc)
    $chunks{$th}=[base(68,sibling=>$sib,moniker=>$mh).pack('vvv',$target,SAME_BLOCK,0x4197),3];
  }
  $chunks{$mh}=[moniker($label,0xff),2];
}

# question dialog, built like the input dialog of GeoZeit: GenSummons in an
# invisible group, text display for the question, reply bar Ja / Nein
$chunks{$D{grp}}=[base(80,sibling=>[$primary_h|1,SAME_BLOCK],child=>[$D{dlg},SAME_BLOCK]).pack('C',0x0c),3];
$chunks{$D{dlg}}=[base(84,sibling=>[$I{dlg},SAME_BLOCK],child=>[$D{prompt},SAME_BLOCK],moniker=>$D{dlgm},hints=>$D{dlgh}).pack('C12',0x62,(0)x10,0x80),3];
$chunks{$D{dlgm}}=[moniker($title,0xff),2];
$chunks{$D{dlgh}}=[pack('v4',0x401d,4,0x402a,4),2];
$chunks{$D{prompt}}=[base(85,sibling=>[$D{bar},SAME_BLOCK]).pack('v10',0,0,0x2000,0,0,0x011a,0xffff,0,0x01a0,5).pack('CC',0x02,0x40),3];
$chunks{$D{bar}}=[base(80,sibling=>[$D{dlg}|1,SAME_BLOCK],child=>[$D{ok},SAME_BLOCK],hints=>$D{barh}).pack('C',0x02),3];
$chunks{$D{barh}}=[pack('vv',0x4042,4),2];
$chunks{$D{ok}}=[base(68,sibling=>[$D{can},SAME_BLOCK],moniker=>$D{okm},hints=>$D{okh}).pack('vvv',0,0x1000,0x0c07),7];
$chunks{$D{okm}}=[moniker(T('Ja','Yes'),0xff),2];
$chunks{$D{okh}}=[pack('vv',0x4003,4),2];
$chunks{$D{can}}=[base(68,sibling=>[$D{bar}|1,SAME_BLOCK],moniker=>$D{canm},accel=>0x0f1b,states=>0xc080).pack('vvv',0,0,0),3];
$chunks{$D{canm}}=[moniker(T('Nein','No'),0xfe),2];   # ESC = Nein

# ---- "Info ueber Font-Installer" (BeispielApp 2.4, as Translator / Net) ----
# GenSummons (84) in the invisible group; inside a GenView of fixed size
# INFO_W x INFO_H whose output is the process (src/info.inc draws name,
# version, JME logo and copyright) and a reply bar with "OK" (default; state
# 0x80 closes; moniker byte 0xFE = cancel button, so ESC closes; accelerator
# 0x0F1B as well)
my ($iw,$ih)=(260,258);
$chunks{$I{dlg}}=[base(84,sibling=>[$O{dlg},SAME_BLOCK],child=>[$I{view},SAME_BLOCK],moniker=>$I{dlg_m},hints=>$I{dlg_h}).pack('C12',0x62,(0)x10,0x80),3];
$chunks{$I{dlg_m}}=[moniker(T("Info \x9fber Font-Installer","About Font Installer"),0xff),2];
$chunks{$I{dlg_h}}=[pack('v4',0x401d,4,0x402a,4),2];
{ my $v=base(75,sibling=>[$I{bar},SAME_BLOCK]); $v.="\0" x (71-length($v));
  my %f=(0x20=>1,0x24=>1,0x2a=>15,0x2e=>0x8000,0x32=>$iw,0x34=>$ih,0x36=>$iw,0x38=>$ih,0x3a=>10,0x3c=>10,0x3e=>20,0x40=>15,0x44=>0x1000);
  set16(\$v,$_,$f{$_}) for keys %f; substr($v,0x46,1)=pack('C',1); $chunks{$I{view}}=[$v,7]; }
$chunks{$I{bar}}=[base(80,sibling=>[$I{dlg}|1,SAME_BLOCK],child=>[$I{ok},SAME_BLOCK],hints=>$I{bar_h}).pack('C',0x02),3];
$chunks{$I{bar_h}}=[pack('vv',0x4042,4),2];
$chunks{$I{ok}}=[base(68,sibling=>[$I{bar}|1,SAME_BLOCK],moniker=>$I{ok_m},accel=>0x0f1b,hints=>$I{ok_h},states=>0xc080).pack('vvv',0,0,0),3];
$chunks{$I{ok_m}}=[moniker('OK',0xfe),2];
$chunks{$I{ok_h}}=[pack('vv',0x4003,4),2];

# ---- "Schriftdatei zum Oeffnen waehlen": the GeoWorks file selector ----
# as the open dialog of the PDF-Betrachter (there from WORLD\VIEWER.GEO):
# GenSummons (attributes 0x6A ... 0x40), hints 0x4200 / 0x402A / 0x4041;
# GenGlyph title; GenFileSelector (99, 225 bytes, hint 0x401F) with the
# search flags 0xD018 (folders, DOS files), mask *.FNT and the action
# message 0x0C09 to the process; reply bar with "Oeffnen" (default, 0x0C09)
# and "Abbruch" (0xFE = ESC)
$chunks{$O{dlg}}=[base(84,sibling=>[$D{grp}|1,SAME_BLOCK],child=>[$O{glyph},SAME_BLOCK],hints=>$O{dlg_h}).pack('C12',0x6a,(0)x10,0x40),3];
$chunks{$O{dlg_h}}=[pack('v6',0x4200,4,0x402a,4,0x4041,8).pack('v2',0x38,0x10),2];
$chunks{$O{glyph}}=[base(81,sibling=>[$O{fs},SAME_BLOCK],moniker=>$O{glyph_m}).pack('v',0),3];
$chunks{$O{glyph_m}}=[moniker(T("Schriftdatei zum \x85ffnen w\x8ahlen","Select a font file to open"),0xff),2];
{ my $f=base(99,sibling=>[$O{bar},SAME_BLOCK],hints=>$O{fs_h}); $f.="\0" x (225-length($f));
  substr($f,0xb6,2)=pack('v',0xd018);
  substr($f,0xc8,1)=pack('C',0x31);
  substr($f,0xc9,6)=pack('vvv',0,0x1000,0x0c09);
  substr($f,0xcf,6)="*.FNT\0";
  $chunks{$O{fs}}=[$f,3]; }
$chunks{$O{fs_h}}=[pack('vv',0x401f,4),2];
$chunks{$O{bar}}=[base(80,sibling=>[$O{dlg}|1,SAME_BLOCK],child=>[$O{open},SAME_BLOCK],hints=>$O{bar_h}).pack('C',0x82),3];
$chunks{$O{bar_h}}=[pack('vv',0x4042,4),2];
$chunks{$O{open}}=[base(68,sibling=>[$O{cancel},SAME_BLOCK],moniker=>$O{open_m},hints=>$O{open_h}).pack('vvv',0,0x1000,0x0c09),7];
$chunks{$O{open_m}}=[moniker(T("\x85ffnen","Open"),0),2];
$chunks{$O{open_h}}=[pack('vv',0x4003,4),2];
$chunks{$O{cancel}}=[base(68,sibling=>[$O{bar}|1,SAME_BLOCK],moniker=>$O{cancel_m},accel=>0x0f1b,states=>0xc080).pack('vvv',0,0,0),3];
$chunks{$O{cancel_m}}=[moniker(T('Abbruch','Cancel'),0xfe),2];

for my $c (0x24..$last) { next if $c%2; die sprintf("chunk %x missing\n",$c) unless $chunks{$c} || $c==0x3c || $c==0x3e; }
$chunks{0x3c}=["\0",2]; $chunks{0x3e}=["\0",2];
my $count=($last+2-0x20)/2; $count++ if $count%2;
$res[3]{data}=object_block(3,\%chunks,$count);

# ---- application block with icon moniker list (resource 4) ----
my $app=pack('v14',0x3000,71,0,8,0,0,0,0,0x24,0x1003,0x2a,0,0,0x4000);
$app.="\0" x (198-length($app));
set16(\$app,28,0x28); substr($app,30,4)=$token; substr($app,197,1)=pack('C',0x80);
my @types=([5,0x20c6],[6,0x20c1],[7,0x10c6],[8,0x10c1],[9,0x20e1],[10,0x10e1]);
my $list=pack('vvv',0x1081,0x26,0x4000); $list.=pack('vvv',$_->[1],0x22,0x1000|$_->[0]) for @types;
$res[4]{data}=object_block(4,{0x24=>[$app,3],0x26=>[text_moniker($title),2],0x28=>[pack('v4',0x24,0x1003,0,0),2],0x2a=>[$list,2]},6);
for my $t (@types) {
  my ($n)=@$t; my $b=object_block($n,{0x22=>[slurp("$dir/mon_$n.bin"),2]},2);
  substr($b,4,2)=pack('v',0xc000); push @res,{data=>$b,flags=>0x1c7a,relocations=>[[0x23,0,0]]};
}
my $new=build_geode(name=>$g->{name},extension=>$g->{extension},long_name=>$title,token=>$token,
  attributes=>$g->{attributes},file_type=>1,release=>$g->{release},protocol=>$g->{protocol},
  kernel_protocol=>$g->{kernel_protocol},udata_size=>$g->{udata_size},resources=>\@res,
  imports=>[(map {{name=>$_->{name},attributes=>$_->{attributes},protocol=>$_->{protocol}}} @{$g->{imports}}),
            {name=>'spool',attributes=>16384,protocol=>[613,0]}],
  process_class=>[1,0x40],application_object=>[4,0x24]);
open my $f,'>:raw',$out or die; print $f $new->{raw}; close $f;
printf "%s: %d bytes, %d resources, %d methods, chunks 24h..%xh\n",$out,length($new->{raw}),scalar @res,$nm,$last;
