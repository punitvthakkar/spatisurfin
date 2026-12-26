const uint32_t uiYel=rgb(255,214,0),uiInk=rgb(24,20,24),uiCream=rgb(255,246,230),uiU8=rgb(34,84,160),uiGreen=rgb(110,205,120);
static UiV uiBuf[30000]; static int uiN=0;
static void uiFlush(){ if(uiN)rdUI(uiBuf,uiN); uiN=0; }
static inline uint32_t uiA(uint32_t c,float a){ return (c&0xffffff)|((uint32_t)(clampf(a,0,1)*(c>>24))<<24); }
static inline float uiS(){ return gDp>0?gDp:gH/411.f; }
static inline UiV*uiRes(int n){ if(uiN+n>30000)uiFlush(); UiV*r=uiBuf+uiN; uiN+=n; return r; }
static void uiQuad4(UiV a,UiV b,UiV c,UiV d){ UiV*q=uiRes(6); q[0]=a;q[1]=b;q[2]=c;q[3]=a;q[4]=c;q[5]=d; }
static void uiRect(float x,float y,float w,float h,uint32_t c){ uiQuad4({x,y,0,0,c},{x+w,y,0,0,c},{x+w,y+h,0,0,c},{x,y+h,0,0,c}); }
static void uiGrad(float x,float y,float w,float h,uint32_t c,uint32_t c2){ uiQuad4({x,y,0,0,c},{x+w,y,0,0,c},{x+w,y+h,0,0,c2},{x,y+h,0,0,c2}); }
static void uiTri(v2 a,v2 b,v2 c,uint32_t k){ UiV*q=uiRes(3); q[0]={a.x,a.y,0,0,k};q[1]={b.x,b.y,0,0,k};q[2]={c.x,c.y,0,0,k}; }
static void uiDisc(float x,float y,float r,uint32_t c){ uiQuad4({x-r,y-r,-1,-1,c},{x+r,y-r,1,-1,c},{x+r,y+r,1,1,c},{x-r,y+r,-1,1,c}); }
static void uiPanel(float x,float y,float w,float h,float r,uint32_t c){
  x=roundf(x);y=roundf(y);w=roundf(w);h=roundf(h);r=roundf(std::min(r,std::min(w,h)*.5f)); float X=x+w,Y=y+h;
  uiRect(x+r,y,w-2*r,h,c); if(h>2*r){uiRect(x,y+r,r,h-2*r,c);uiRect(X-r,y+r,r,h-2*r,c);}
  uiQuad4({x,y,-1,-1,c},{x+r,y,0,-1,c},{x+r,y+r,0,0,c},{x,y+r,-1,0,c}); uiQuad4({X-r,y,0,-1,c},{X,y,1,-1,c},{X,y+r,1,0,c},{X-r,y+r,0,0,c});
  uiQuad4({x,Y-r,-1,0,c},{x+r,Y-r,0,0,c},{x+r,Y,0,1,c},{x,Y,-1,1,c}); uiQuad4({X-r,Y-r,0,0,c},{X,Y-r,1,0,c},{X,Y,1,1,c},{X-r,Y,0,1,c}); }
static void uiStroke(const v2*p,int n,float w,uint32_t c,bool closed=false){
  float h=w*.5f; if(n<1)return; if(n==1){uiDisc(p[0].x,p[0].y,h,c);return;} int segs=closed?n:n-1;
  auto P=[&](int i){return p[(i%n+n)%n];}; auto cap=[&](v2 a,v2 d){v2 s{-d.y*h,d.x*h},e=a+d*h; uiQuad4({a.x+s.x,a.y+s.y,0,1,c},{e.x+s.x,e.y+s.y,1,1,c},{e.x-s.x,e.y-s.y,1,-1,c},{a.x-s.x,a.y-s.y,0,-1,c});};
  for(int i=0;i<segs;i++){ v2 a=P(i),b=P(i+1),d=norm(b-a); if(d.x==0&&d.y==0)continue; v2 nn{-d.y,d.x},na=nn,nb=nn; bool ca=true,cb=true;
    if(i>0||closed){v2 e=norm(a-P(i-1));float k=dot(e,d);if(k>.6f){v2 m{-e.y,e.x};na=(m+nn)/(1+k);ca=false;}}
    if(i<segs-1||closed){v2 e=norm(P(i+2)-b);float k=dot(e,d);if(k>.6f){v2 m{-e.y,e.x};nb=(m+nn)/(1+k);cb=false;}}
    na*=h;nb*=h; uiQuad4({a.x+na.x,a.y+na.y,0,1,c},{b.x+nb.x,b.y+nb.y,0,1,c},{b.x-nb.x,b.y-nb.y,0,-1,c},{a.x-na.x,a.y-na.y,0,-1,c});
    if(ca)cap(a,-d); if(cb)cap(b,d); } }
static void uiLine(float x0,float y0,float x1,float y1,float w,uint32_t c){ v2 p[2]={{x0,y0},{x1,y1}}; uiStroke(p,2,w,c); }
static void uiArc(float x,float y,float r,float a0,float a1,float w,uint32_t c){ v2 p[49]; bool cl=a1-a0>6.28f; int n=clampf(r*.5f,12,48); for(int i=0;i<=n;i++){float a=lerp(a0,a1,(float)i/n);p[i]={x+r*cosf(a),y+r*sinf(a)};} uiStroke(p,cl?n:n+1,w,c,cl); }
static void uiRing(float x,float y,float r,float w,uint32_t c){ uiArc(x,y,r,0,2*PI,w,c); }

static const char uiFontData[]=
  "#D#v%#+$L$i$I%~$L&%$`&%$b%~$`$i$^$g$N$g#3$I$1$E$6$D$=$E$C$I$H$N$L$T$M$[$L$a$H$d$C$e$=$d$6$a$1$[$.$T$-$N$.#E#n%#+$4%L$2%~$4&$$G&$$J%~$G%L$D%I$7%I#+$]%L"
  "$Z%~$]&$$o&$$q%~$o%L$m%I$_%I#F$p%#`%g%:%S%:%Q%9%L$s%M$q%^$q%`$o%`$_%^$]%J$]%I$[%B$3%@$1%-$1%+$2%+$4%1$[%0$]$i$]$h$[$a$3$_$1$K$1$I$2$I$4$O$[$N$]$>$]$<$"
  "_$<$o$>$q$Q$q$R$s$X%9$W%:$H%:$E%=$E%M$H%O$Z%O$[%P$c%x$e%{$x%z$z%z$z%x$t%P$u%O%<%O%=%P%C%x%F%{%Y%z%[%z%[%x%U%P%V%O%g%O%j%M%i%=#+%4$s%9%9%9%:$r%:$q%9$k$"
  "s$l$q%3$q#G$U$#o%E$:%7$0%#$*$~$*$~#t$|#r$k#r$i#t$i$*$h$+$S$0$D$:$;$I$8$[$8$c$:$e$L$e$N$c$N$]$Q$P$X$G$f$A$v$?%($A%3$F%9$N%;$Y%7$g%*$q$n$}$_%'$R%-$A%<$<"
  "%G$:%T$=%f$F%t$T%}$g&&$h&($h&;$k&=${&=$}&;$}&'$~&&%5%|%D%r%M%c%P%P%P%K%N%I%<%I%:%K%:%O%7%[%0%f%$%l$q%n$d%m$Y%h$S%`$Q%U$R%M$U%G$b%>$l%9$z%3%.%,%:%&%C${"
  "%K$s%P$h%R$Z%O$H#H%?(#9$S%=$K%C$F%K$B%T$@%^$B%h$F%q$K%y$S%~$]&&$g&'$q&&$y%~%+%q%/%h%0%^%/%T%+%K$y%=$q%9$g%8$]%9#-$^$-$^$/%b&#%d&%%q&%%s&$%r%~$o$.$l$,$"
  "`$,#3$w%M${%U$}%^${%g$v%n$o%s$g%t$^%s$V%n$Q%g$P%^$Q%U$V%M$^%I$g%G$o%I#9%W$/%P$5%J$<%F$E%E$O%F$X%J$b%P$j%W$p%a$s%k$u%u$s%~$p&/$b&3$X&4$O&3$E&/$<%~$/%u$"
  "+%k$*%a$+#3%{$?&#$F&%$O&#$W%{$_%t$d%k$f%c$d%[$_%V$W%T$O%V$F%[$?%c$:%k$8%t$:#I$r&#T%l$.%j$,%T$,%Q$.%D$<%C$<%7$4%+$.$l$*$W$-$F$5$;$B$8$T$:$e$A$r$M$~$]%-"
  "$]%.$P%=$J%H$E%Z$F%f$K%p$Q%x$[%~$g&&$s&'%*&$%9%x%C%k%F%Y%D%K%=%?%2%3%$%)%$%'%0$t%C$_%E$]%O$j%V$s%Y$s%h$k%i$h%^$X%S$L%T$J%_$>%l$/#3$d%h$_%a$^%X$a%M$g%F"
  "$p%:$q%9$|%A%(%I%-%P%.%Y%-%b%(%h$}%l$t%m$k%l#3%5$L%5$N%,$X%&$`%#$c$m$w$k$x$`$o$W$g$R$_$P$T$R$K$W$D$a$@$l$>$~$B#J#G$#+$4%M$2%~$4&$$H&$$J%~$H%M$F%K$7%K#"
  "K#m$#:$H#p$<$*$3$C$-$a$+%#$-%B$3%`$=%z$I&3$L&4$a&4$a&2$U%x$M%^$H%A$F%#$H$a$M$D$U$+$a#r$a#p$_#o$K#o#L#m$#;$X&3$e%z$o%`$u%C$w%%$u$b$o$D$e$*$X#p$U#o$C#o$"
  "A#p$A#r$K$,$T$E$Y$b$[%$$Y%B$T%_$K%x$A&2$A&3$C&4$V&4#M$,$#O$V%6$V%S$U%S$<%D$:%C$8%E$3%O$4%Q$N%`$O%`$N%a$4%o$3%q$8%{$:%|$<%|$U%n$V%n$V&.$Y&1$c&1$f&.$f%n"
  "$g%n%%%|%&%|%(%{%-%s%-%r%,%o$n%a$m%`$n%`%,%Q%-%O%-%M%(%E%'%C%%%D$g%S$f%S$f%6$c%3$Y%3#N$D$#9%D%&%D$r%A$p$v$p$u$o$u$G$s$E$c$E$a$G$a$o$_$p$7$p$5$r$5%&$7%"
  ")$a%)$a%Q$c%T$s%T$u%Q$u%)%A%)#O#f$#-$;#s$:#u$D$Q$G$S$X$S$Z$R$Z$P$K#u$H#r$=#r#P$,$#+$5$q$5%%$7%(%)%(%,%%%,$q%)$o$7$o#Q#i$#3$B$0$?$6$>$<$?$B$B$H$G$K$N$L"
  "$T$K$Y$H$^$B$_$<$^$6$Y$0$T$-$N$,$G$-#R$2$#+$3$/$o&#$r&%%)&%%+%~$K$.$H$,$5$,#S$V%#5$J$8$?$I$<$_$<%M$?%d$J%u$]&$$s&'%.&$%@%u%K%d%O%M%O$_%K$I%@$8%.$-$s$*"
  "$]$-#5%/$G%5$P%7$^%7%O%5%[%/%f%%%l$s%n$g%l$]%f$V%[$T%O$T$^$V$P$]$G$g$@$s$>%%$@#T#|$#2$Z&%$o&%$q%~$q$.$o$,$Z$,$X$.$X%h$W%h$<%_$;%_$:%a$8%o$:%r$V&$#U$P$"
  "#Q$Y$A%J$A%L$>%L$.%J$,$<$,$:$.$:$>$;$A$C$J$P$Y$c$o$t%(%%%9%-%H%/%S%-%_%'%g$z%l$o%n$c%l$Y%g$S%_$Q%S$Q%K$O%I$<%I$9%K$9%V$;%d$@%n$H%w$S%~$a&&$o&'$}&&%/%}"
  "%9%v%A%l%F%a%G%T%E%E%=%5%1%#$u$b$Y$B#V$K$#W%F$d%B$J%:$=%/$2$}$,$m$*$[$,$M$3$A$>$:$L$8$U$7$a$:$d$M$d$O$a$Q$S$U$K$[$D$c$@$m$?$x$A%%$F%*$P%-$Y%-$e%)${$|%"
  "+$m%/$b%+$`%+$^%,$T%9$S%;$T%<%$%k%#%l$<%l$9%o$9%~$<&%%B&%%D%~%D%l%C%j$y%?$y%>$z%=%)%;%3%6%;%.%A%$%E$s#W$V$#C%Q$o%Q$_%O$[%D$[%C$Z%C$.%A$,%.$,%+$.%+$Z%*"
  "$[$9$[$7$_$7$l$8$o$j&#$m&%%%&%%&&$%'%~$R$s$R$r$S$q%*$q%+$s%+%<%.%>%A%>%C%<%C$s%D$q%O$q#X$K$#V%I$d%F$M%?$?%4$4%%$-$p$*$_$,$P$3$D$>$=$L$:$X$=$Z$P$Z$S$X$"
  "T$S$X$K$_$D$f$@$o$?$y$@%%$E%+$K%/$T%0$d%/$s%,${%&%&$z%)$p%+$_%&$W$}$T$w$Q$u$=$u$:$w$:%~$=&%%?&%%B%~%B%o%?%l$T%l$R%k$R%6$T%5$b%=$s%@%'%>%5%7%@%-%F${#Y$"
  "K%#P%I$c%G$T%D$H%<$;%2$2%$$,$q$*$_$,$P$3$E$=$>$K$:$d$:%U$>%h$H%w$Y&$$o&'$}&&%-%~%7%w%?%n%C%d%E%W%E%Q%B%O%/%O%-%Q%-%T%+%_%%%g$y%l$o%n$d%l$Z%g$T%^$R%S$R"
  "%3$S%2$T%3$b%<$t%?%*%<%8%4%B%'%G$u#2%1$c%0$o%,$x%#%'$p%+$a%'$V$w$S$n$R$b$V$P$Z$H$`$C$p$?%#$C%-$O#Z$@$#6$M$-$M$/%+%k%+%l$I%l$H%k$H%`$E%]$6%]$4%`$4%~$6&"
  "%%B&%%E%~%E%n%D%k$g$.$e$,$O$,#[$L&#K%H$_%F$O%A$B%9$8%/$0$~$,$o$*$`$,$R$0$G$8$?$C$:$O$8$_$:$l$>$x$E%&$N%-$N%/$B%;$=%G$;%S$=%b$D%o$K%x$U%~$b&&$o&($|&&%,"
  "%~%5%x%=%o%C%b%E%S%C%F%>%;%2%/%2%-%<%&%C$x%F$l#1$S%S$T%J$X%C$b%:$o%7$|%:%)%C%,%J%-%S%*%a$}%k$o%o$a%k$V%a#3%/$a%.$l%+$u$~$~$o%%$`$~$V$u$R$l$Q$a$R$T$V$K"
  "$a$B$o$?$|$B%*$J%.$T#]$K%#P%F%I%F$W%B$E%8$6%'$-$o$*$a$+$S$0$I$6$B$?$=$I$<$V$<$Z$>$^$Q$^$T$Z$T$X$U$N$[$F$d$A$o$?$y$A%&$F%,$O%.$Z%.${%-${$|$q$i$n$[$p$O$"
  "t$F$|$>%*$9%8$8%I$9%X$<%e$D%r$N%{$]&%$m&'$~&%%0%z%;%p%B%b#4%.%K%+%^%'%e$}%j$m%n$e%m$^%j$S%^$P%T$P%I$Q%>$T%5$_%*$m%'$|%*%*%5%-%?#^#{%#3$L%+$H%1$G%7$H%="
  "$L%C$Q%F$W%G$^%F$c%C$g%=$h%7$g%1$c%+$^%($W%'$Q%(#3$L$3$H$8$G$?$H$E$L$J$Q$N$W$O$^$N$c$J$g$E$h$?$g$8$c$3$^$0$W$/$Q$0#_#r%#3$G%*$C%/$B%6$C%=$G%B$M%F$T%G$"
  "Z%F$a%B$f%=$g%6$f%/$b%*$[%&$T%%$L%&#,$C#t$C#v$J$P$L$R$^$R$`$P$T#v$Q#s$E#s#`$D$#3%C$6%A$6$6$e$5$h$5$y$7$|%A%O%B%O%D%M%D%;%B%8$N$q$N$p%B$M%D$J%D$8#a$D%#"
  "+$5%0$5%?$7%B%A%B%D%?%D%0%A%-$7%-#+$5$X$5$i$7$k%A$k%D$i%D$X%A$V$7$V#b$D$#3$7$6$5$8$5$J$7$M%*$p%*$q$7%8$5%;$5%M$6%O$8%O%B$|%D$y%D$h%B$e$8$6#c$@%#L$X$c$"
  "X$p$Y$z$_%'$f%.$o%6$x%=%#%D%'%K%(%T%&%_$}%g$t%l$i%n$^%l$T%g$O%_$M%S$M%M$J%K$8%K$5%N$5%S$7%a$<%m$C%v$N%}$[&&$j&'%#&$%3%w%=%h%@%U%=%B%3%5%&%)$u$z$q$o$q$"
  "c$o$a$Z$a#3$X$1$T$6$S$<$T$C$X$H$^$K$d$L$k$K$p$H$s$C$t$<$s$6$p$1$k$-$d$,$^$-#d%;%#|%l%f%|%Z&,%K&3%9&6%$&5$s&0$^&&$M%u$D%e$@%T$C%J$L%H$L%=$D%/$A$~$B$t$H"
  "$m$O$j$Y$i$a$k$o$l${$o%)$u%3$}%;%+%@%6%A%B%?%K%9%L%:%L%>%O%@%[%@%^%?%^%=%V$g%V$c%W$[%Z$U%`$Q%f$P%o$R%w$X%|$d&$$r&$%#&#%5%y%C%o%O%Z%[%A%`%,%^$u%U$d%I$V"
  "%8$M%#$J$f$L$S$R$D$[$7$h$-$w$'%-$%%D$(%N$+%V$/%W$/%Y$.%`$'%a$%%`$#%U#y%H#u%*#q$q#s$^#{$N$+$C$;$<$O$:$g$:$o$?%-$J%D$Z%V$o%e%*%m%B%p%X%m#2%;$S%C$_%E$g%G"
  "$s%G%%%B%/%7%3%+%/%#%%$}$z${$o$z$c$z$_%#$S%/$O#e$g%#4%M$.%D$K%C$L$X$L$V$K$N$.$J$,$6$,$4$/$l&#$o&%%,&%%/&#%g$/%h$.%e$,%P$,#*$^$`%=$`%=$a$|%c${%d${%c$^$"
  "a#f$e&#7%C%+%Q$}%Z$o%^$]%Y$H%N$8%<$/%&$,$C$,$@$.$@%~$C&%%$&%%;%~%M%u%W%g%[%Q%X%A%P%5%C%,#/$X%k$X%5%$%5%1%6%;%<%A%D%C%O%A%[%;%e%1%j%$%l$Z%l#0%=$I%C$R%E"
  "$_%C$k%=$u%3${%%$}$Z$}$X${$X$B$Z$A%&$A%3$C#g$a$#V$Y$1$M$:$C$E$>$S$<$d$<%I$>%Y$C%h$M%s$Y%|$i&%$z&'%/&%%=%|%J%t%S%i%Y%Z%[%K%Z%I%X%H%E%G%C%I%C%J%@%X%9%d%"
  "-%l$z%n$k%l$_%d$V%X$T%J$T$c$V$T$_$H$k$A$z$?%-$A%9$H%@$T%C$c%C$d%E$f%X$e%[$c%Y$R%S$D%J$9%=$1%/$,$z$*$i$,#h$c%#1$@$.$@%~$C&%%%&%%<%~%N%s%Z%c%^%N%^$_%Z$J"
  "%N$:%<$/%%$,$C$,#1$Z$A%%$A%3$C%=$J%C$T%E$c%E%K%C%X%=%c%3%j%%%l$Z%l$X%k$X$B#i$_$#;%W%l$Z%l$X%k$X%5$Z%3%;%3%>%1%>$}%;${$Z${$X$z$X$B$Z$A%W$A%Z$>%Z$.%W$,$"
  "C$,$@$.$@%~$C&%%W&%%Z%~%Z%o#j$U$#7%W%l$Z%l$X%k$X%5$Z%3%;%3%>%1%>$}%;${$Z${$X$z$X$.$V$,$C$,$@$.$@%~$C&%%W&%%Y%~%Y%o#k$b$#Z$Y$1$M$:$C$E$>$S$<$e$<%I$>%Y$"
  "C%h$M%s$Y%|$i&%$z&'%/&%%=%|%J%t%S%i%Y%Z%[%L%[%I%X%G%E%G%C%I%C%K%@%Y%8%e%-%l$z%n$k%l$_%d$V%X$T%I$T$d$V$T$_$I$k$A${$?%.$A%9$H%@$R%C$`%C$s%A$u$|$u$y$w$y%"
  "+$|%-%X%-%[%+%[$g%Y$T%S$E%J$:%7$.$z$*$i$,#l$j$#;%I&%%]&%%`%~%`$.%]$,%I$,%G$.%G$z%F${$Z${$X$z$X$.$V$,$C$,$@$.$@%~$C&%$V&%$X%~$X%5$Z%3%F%3%G%5%G%~#m#e$#"
  "+$@$.$@%~$C&%$V&%$X%~$X$.$V$,$C$,#n$Y$#A$N$1$B$9$:$D$4$Q$2$a$2$s$5$u$H$u$J$s$J$a$M$R$T$H$`$A$n$?$|$A%+$H%3$R%5$a%5%~%8&%%K&%%M%~%M$a%K$Q%F$D%=$9%1$1%#"
  "$,$n$*$^$,#o$c$#?$@$.$@%~$C&%$V&%$X%~$X%.$Y%-$Z%-%F&$%I&%%`&%%b&$%b%~%%%7%%%5%f$/%f$.%d$,%M$,%K$.$q%$$p%%$o%%$Y$i$X$h$X$.$V$,$C$,#p$V$#/$@$.$@%~$C&%$V"
  "&%$X%~$X$B$Z$A%U$A%W$>%W$.%U$,$C$,#q$|$#>%Z&%%n&%%p%~%p$.%n$,%Z$,%W$.%W%U%V%T%2$y%/$x%&$x%#$y$Z%S$Y%T$X%S$X$.$V$,$C$,$@$.$@%~$C&%$V&%$Y&$%*%=%+%=%W&$#"
  "r$q$#9%O&%%c&%%f%~%f$.%c$,%P$,%M$.$Z%S$Y%S$X%R$X$.$V$,$C$,$@$.$@%~$C&%$V&%$X&#%K$Z%L$Y%M$Z%M%~#s$e%#=$Y$1$M$:$D$F$>$U$<$g$<%F$>%W$D%f$M%r$Y%|$i&%${&'%"
  "0&%%?%|%K%r%U%f%[%W%^%F%^$g%[$U%U$F%K$:%?$1%0$,${$*$i$,#5%:$I%B$U%E$f%E%G%B%V%:%d%.%l${%n$k%l$_%d$V%V$T%G$T$f$V$U$_$I$k$A${$>%.$A#t$]%#7%E%{%O%s%W%i%]"
  "%]%^%M%]%?%W%3%O%)%D$~%8$y%)$w$W$w$W$.$T$,$B$,$?$.$?&#$B&%%*&%%8&$#/%=%7%C%A%E%M%C%Y%=%d%3%j%'%l$W%l$W%0$X%/%'%/%3%1#u$Z%#@%9%|%E%s%N%g%T%X%U%G%U$d%R$"
  "O%I$>%:$2%'$+%&$*%&#o%##m$l#m$j#o$j$*$i$+$T$2$F$>$<$O$9$d$9%G$;%X$@%g$J%s$V%|$e&%$v&'%*&%#5%=%I%;%W%4%d%(%l$v%n$g%l$[%d$S%W$Q%I$Q$e$S$U$[$I$g$A$v$?%($"
  "A%4$I%;$U%=$e#v$b%#>%G$.%#$y%#$z$Z$z$X$y$X$.$V$,$C$,$@$.$@%~$C&%%+&%%9&#%F%{%P%s%W%i%]%]%^%N%[%>%T%1%I%&%;$|%;${%`$/%`$.%^$,%I$,#0$X%k$X%2$Z%1%(%1%4%3"
  "%=%9%C%B%E%N%C%Z%=%d%4%j%(%l$Z%l#w$[$#h$U$0$I$7$?$A$:$M$8$[$8$c$:$e$L$e$O$c$O$]$R$P$Z$G$h$A$y$?%,$A%7$F%>$N%@$Y%?$a%;$g%.$q%$$v$q$}$a%'$S%-$J%4$B%<$<%"
  "G$;%T$?%h$J%w$]&$$u&'%*&%%9%}%F%u%O%k%U%_%W%P%W%K%T%I%A%I%?%K%?%O%<%[%4%f%(%l$t%n$f%m$[%h$T%`$R%U$S%M$V%G$d%>$o%9$~%3%2%,%?%&%I${%Q$s%V$h%X$Z%T$F%H$7%"
  "5$-$w$*$f$,#x$X$#3%W%~%W%n%U%l%%%l%$%k%$$.$}$,$j$,$h$.$h%k$g%l$8%l$6%n$6%~$8&%%U&%#y$i$#A$]$1$P$:$F$E$A$S$?$e$?%~$A&%$T&%$W%~$W$d$Y$T$b$I$n$A$}$?%0$A%"
  "<$I%D$T%G$d%G%~%I&%%]&%%`%~%`$e%^$S%W$E%N$:%A$1%2$,$}$*$l$,#z$_$#3$k$.$4%~$4&#$6&%$J&%$N&#$x$O$y$N$y$O%G&#%I&%%^&%%`%~%)$.%&$,$n$,#{%I$#@$c$.$2%~$2&#$"
  "5&%$I&%$L&#$m$]$o$]%2&#%5&%%H&%%K&#%m$]%n$]&3&#&6&%&H&%&J&$&K%~%z$.%w$,%d$,%a$.%?%T%?%U%>%T$z$.$w$,$e$,#|$`$#?$5$-$5$/$i%($i%)$5%~$4&$$7&%$L&%$N&#$x%<"
  "$y%<%E&#%I&%%^&%%`&$%`%~%+%)%+%'%`$/%`$.%^$,%I$,%E$.$y$q$x$q$N$.$L$,$7$,#}$Z$#5$j$/$j$w$5%~$4&#$6&%$K&%$N&#$u%5$w%5%A&#%D&%%Y&%%[&$%[%~%&$w%&$/%#$,$m$"
  ",#~$R$#7$6$.$6$@$7$C%4%k%4%l$9%l$6%o$6%~$9&%%M&%%O%~%O%m%N%j$Q$B$Q$A%M$A%O$>%O$.%M$,$9$,$#$*$#3$4#j$4&8$7&:$l&:$o&8$o&($l&%$M&%$L&$$L#}$M#|$m#|$o#z$o#"
  "j$m#h$7#h$$$2$#-%5$.%2$,${$,$y$.$=%~$<&#$?&%$R&%$T&#%4$/$%$*$#3%)#h$O#h$L#j$L#z$O#|$n#|$o#}$o&$$n&%$O&%$L&($L&8$O&:%)&:%+&8%+#j$&$:$#3$6$z$6$|$Z&#$^&%"
  "$o&%$q&#%:$|%:${%8$y%($y%%${$g%h$e%h$J${$G$y$8$y$'$D$#+$2$.$2$<$5$?%E$?%G$<%G$.%E$,$5$,$(#W$#.$Y%c$X%b$V%a$I%a$F%c$4%~$4&$$6&%$G&%$J&#$X%d$)$I%#J%,%M%"
  "6%F%=%>%B%4%C%(%C$.%A$,%.$,%+$.%+$8%*$8$v$.$a$*$O$,$B$3$9$?$6$P$9$b$C$o$S$x$j${%+${%+%&%*%0%%%7$y%<$m%=$d%<$[%9$V%5$S%.$P%,$<%/$:%1$?%>$J%I$Y%P$m%R${%"
  "Q#2$}$E%)$M%+$W%+$g%*$h$o$h$a$f$V$b$P$Z$N$Q$O$I$T$C$]$?$g$>$s$@$*$R%#>%M$m%L$[%I$L%A$>%7$3%*$,$u$*$e$.$W$7$V$8$V$.$S$,$@$,$>$.$>%~$@&%$S&%$V%~$V%E$W%E"
  "$e%O$u%R%*%P%8%I%B%>%I%/%L$}#3%5$m%3%#%-%1%$%;$s%=$f%:$]%1$X%#$V$m$X$Z$]$L$f$B$s$?%%$B%/$L%3$Z$+$L$#V$P$4$E$?$>$N$;$[$:$m$;$}$>%/$E%>$P%I$`%P$q%R%'%P%"
  "6%I%B%>%I%1%K%)%H%&%5%#%3%%%2%)%.%1%(%8${%<$q%=$g%<$_%8$X%1$T%)$S$z$R$m$S$`$T$T$X$K$_$D$g$@$q$?${$@%($D%/$K%2$T%2$V%5$W%H$T%J$R%J$Q%I$L%B$>%6$3%'$,$q$"
  "*$`$,$,$R%#>%4&%%G&%%I%~%I$.%G$,%4$,%1$.%1$8%0$7%#$.$o$*$_$,$P$3$F$>$?$L$;$[$:$m$;$}$>%/$E%>$O%I$^%P$o%R%#%O%0%E%1%E%1%~#3%1$m%/%#%+%1$~%:$q%=$d%;$Z%1"
  "$T%#$R$m$T$Z$X$L$c$B$q$?$~$B%+$L%0$Y$-$N%#E%J$e%H$c$S$c$R$b$T$T$X$K$`$D$i$@$u$?%)$C%5$N%9$O%G$E%G$B%?$8%4$0%&$+$s$*$b$,$S$2$H$;$@$H$<$Y$:$m$;$}$=%-$D%"
  "<$O%H$_%P$q%R%+%O%:%F%D%6%I$}#0$_%8$X%2$T%*$R$x$S$w%1$w%2$x%1%(%-%1%'%8${%<$q%=$g%<$.$$$#G$e%g$b%`$a%T$a%Q$b%P$|%P%#%N%#%=$|%:$b%:$a%9$a$.$_$,$J$,$H$."
  "$H%9$G%:$6%:$4%=$4%N$6%P$G%P$H%Q$H%V$I%e$L%p$Q%x$Y%}$e&$$t&%$}&%%#%~%#%n$}%l$w%l$l%k$/$P%#K%3%P%F%P%I%N%I$2%G#|%A#n%8#c%$#Y$f#U$X#V$V#Y$V#k$W#l$Y#m$e#"
  "m$w#o%'#u%.$#%1$3%1$8%/$8%#$/$m$,$]$.$N$4$C$?$<$N$:$[$9$m$:%#$=%1$C%?$N%I$[%P$k%R$~%O%/%F%0%E%1%F%1%N#<%0$^%1$d%1$v%0$|%/%)%,%1%&%8$z%<$q%=$g%<$_%8$X%"
  "1$T%)$R${$Q$m$R$_$T$U$W$L$_$F$g$A$q$@$z$A%&$F%,$L%/$U$0$P$#?%<%F%E%8%H%&%H$.%E$,%2$,%0$.%0$}%.%-%)%5$|%;$q%=$g%;$^%5$W%-$V$}$V$.$S$,$@$,$>$.$>%~$@&%$S"
  "&%$V%~$V%D$e%O$w%R%.%O$1#d%#3$@%j$=%o$<%u$=%|$@&%$F&($L&)$R&($X&%$[%|$]%u$[%o$X%j$R%f$L%e$F%f#+$@$/$@%N$B%P$U%P$X%N$X$/$U$,$B$,$2#b%#3$?%j$;%o$:%u$;%|"
  "$?&%$D&($J&)$Q&($V&%$Y%|$Z%u$Y%o$V%j$Q%f$J%e$D%f#5#}#V#}#f$$#i$0#j$8#n$=#v$>$%$>%N$A%P$T%P$V%N$V$%$U#r$Q#g$K#^$A#W$4#T$$#S$3$H$#<$>$.$>%~$@&%$S&%$V%~$"
  "V$y$W$y%*%O%-%P%C%P%E%O%E%M%$%(%$%'%J$/%K$.%H$,%4$,%1$.$p$s$o$s$V$X$V$.$S$,$@$,$4#_$#+$>$.$>%~$@&%$S&%$V%~$V$.$S$,$@$,$5%;$#V&*%G&2%9&5%'&5$.&2$,%|$,%"
  "y$.%y$~%w%-%r%6%j%;%`%=%T%;%L%6%G%-%E%#%E$.%B$,%/$,%-$.%-$~%+%-%&%6$z%;$p%=$e%;$]%6$W%-$V%#$V$.$S$,$@$,$>$.$>%N$@%P$S%P$V%N$V%E$W%E$e%O$x%R%(%Q%1%M%9%"
  "G%?%?%A%?%H%G%Q%M%[%Q%h%R%y%O$6$P$#?%<%F%E%8%H%&%H$.%E$,%2$,%0$.%0$}%.%-%)%5$|%;$q%=$g%;$^%5$W%-$V$}$V$.$S$,$@$,$>$.$>%N$@%P$S%P$V%N$V%D$e%O$w%R%.%O$7"
  "$S%#;$Q$3$F$?$>$N$;$]$:$m$;$}$>%/$E%>$Q%I$a%P$s%R%(%P%6%I%B%>%I%/%M$}%N$m%M$]%I$N%B$?%6$3%($,$s$*$a$,#9%($D%.$K%3$T%5$`%5$z%3%(%/%1%(%8$|%<$r%=$h%<$`%"
  "8$Y%1$T%($R$z$R$`$T$T$Y$K$`$D$i$@$s$?$|$@$8$T%#>%O$l%M$[%K$M%D$>%9$3%,$,$w$*$f$-$X$7$W$7$W#Z$T#W$B#W$?#Z$?%N$B%P$T%P$W%N$W%E$X%E$f%O$w%R%+%P%8%I%C%?%J"
  "%0%M$}#3%6$m%5$~%0%0%&%:$t%=$g%:$^%0$Y%#$W$m$Y$Y$_$L$h$B$t$?%%$B%.$K%4$Y$9$T%#>%4%P%G%P%I%N%I#Z%G#W%4#W%1#Z%1$7%0$7%#$-$o$*$^$,$O$3$E$>$>$M$;$[$:$l$;$"
  "}$?%0$F%?$P%I$_%P$o%R%#%O%0%E%1%E%1%N#3%1$m%0%#%+%0$~%:$q%=$c%:$X%0$T$~$R$m$T$Y$Z$K$d$B$q$?$~$B%+$L%/$Y$:$%$#8%)%N%*%K%&%9%#%7$u%9$q%9$g%6$^%0$W%($V$y"
  "$V$.$S$,$@$,$>$.$>%N$@%P$S%P$V%N$V%@$e%M$v%Q$;$B$#`$P$/$F$4$>$;$:$D$8$M$8$P$:$R$L$R$O$P$O$N$Q$H$W$B$`$>$k$=$u$>$}$B%'$G%($N%'$T$~$Y$u$^$i$a$P$j$@$u$;$"
  "~$9%-$<%<$F%H$U%O$j%Q$x%P%(%M%1%G%9%@%=%7%?%-%<%*%+%*%(%-%&%4$}%:$u%=$j%?$`%=$W%:$R%5$P%/$R%($W%$$`$|$m$x%)$p%9$d%?$[%@$P%=$@%3$4%#$-$k$*$]$,$<$$$#E${"
  "%=$`%=$_%;$_$T$`$K$c$E$j$B$r$@$y$@$|$>$|$.$y$,$n$,$]$-$P$2$I$<$G$L$G%;$F%=$6%=$4%?$4%N$6%P$F%P$G%Q$G%p$I%r$[%r$_%p$_%Q$`%P${%P$}%N$}%?$=$N$#B%1%P%C%P%"
  "F%N%F$.%C$,%1$,%.$.%.$8%-$8$|$.$j$*$^$+$S$/$I$5$B$=$=$G$<$T$<%N$>%P$Q%P$T%N$T$[$U$O$Z$F$d$A$o$?$z$A%'$G%,$P%.$[%.%N$>$C$#3$]$.$3%M$3%O$5%P$J%P$M%N$j$O"
  "$k$N$k$O%+%N%-%P%C%P%E%M$x$.$u$,$`$,$?%'$#@$W$.$3%M$3%N$5%P$I%P$L%N$d$N$e$N$~%N%%%P%6%P%9%N%Q$N%S$N%l%N%o%P&&%P&(%O&(%M%`$.%^$,%I$,%F$.%.%'%-%(%-%'$q$"
  ".$o$,$Z$,$@$E$#@$2$-$3$/$]$l$]$m$3%M$2%O$4%P$I%P$L%O$j%$$k%$%-%O%/%P%E%P%G%O%G%M$y$m$y$l%G$/%G$.%E$,%1$,%.$.$m$X$l$Y$k$X$M$.$J$,$4$,$A$?$#@$8#X$8#h$:#"
  "j$;#j$K#l$T#u$X#}$]$+$]$-$2%M$2%O$4%P$H%P$K%N$h$K$i$J$j$K%*%N%-%P%A%P%C%M$q$#$k#p$e#f$_#^$V#Y$J#V$<#U$:#U$B$9$#6$4$.$4$C$x%9$x%:$7%:$5%=$5%N$7%P%7%P%9"
  "%N%9%<%8%9$P$C$P$B%7$B%9$?%9$.%7$,$6$,$C#v$#S$L#o$F#x$E$)$E$_$D$h$A$o$=$s$7$u$4$x$4%+$7%-$=%/$A%4$D%:$E%C$E%x$F&*$L&3$T&8$b&:$t&:$w&8$w&($t&%$l&%$d&#$"
  "_%y$^%p$^%A$]%6$Z%.$V%($P%$$P%#$V${$Z$u$]$l$^$b$^$2$_$($d#~$l#|$t#|$w#z$w#j$t#h$b#h$T#i$D#P$#+$6#v$6&2$9&4$L&4$N&2$N#v$L#t$9#t$E#v$#P$7#h$4#j$4#z$7#|$"
  "@#|$E#}$J$%$M$*$N$2$N$l$Q$u$U${$[%#$[%$$U%($Q%.$N%6$N%p$L%y$G&#$@&%$7&%$4&($4&8$7&:$I&:$V&8$_&3$e&*$g%x$g%:$j%3$n%/$t%-$w%+$w$x$t$u$n$s$j$o$g$h$g$)$e#"
  "x$_#o$V#i$I#h$F$H$#?$x$f$l$l$a$q$W$s$M$p$E$i$D$i$B$h$7$o$6$s$;${$B%&$L%*$V%,$b%*$m%%$r$~${$z%'$y%/${%7%'%:%'%F${%G$x%B$p%;$j%2$e%($d%1$g'#4%M$.%D$K%C$"
  "L$X$L$V$K$N$.$J$,$6$,$4$/$l&#$o&%%,&%%/&#%g$/%h$.%e$,%P$,#*$^$`%=$`%=$a$|%c${%d${%c$^$a#3%+&>%'&D%&&J%'&P%+&V%0&Y%6&Z%<&Y%A&V%E&P%F&J%E&D%A&>%<&;%6&:%"
  "0&;#3$X&>$U&D$T&J$U&P$X&V$^&Y$e&Z$k&Y$p&V$s&P$u&J$s&D$p&>$k&;$e&:$^&;%C$e'#=$Y$1$M$:$D$F$>$U$<$g$<%F$>%W$D%f$M%r$Y%|$i&%${&'%0&%%?%|%K%r%U%f%[%W%^%F%^"
  "$g%[$U%U$F%K$:%?$1%0$,${$*$i$,#5%:$I%B$U%E$f%E%G%B%V%:%d%.%l${%n$k%l$_%d$V%V$T%G$T$f$V$U$_$I$k$A${$>%.$A#3%*&>%&&D%%&J%&&P%*&V%/&Y%5&Z%<&Y%A&V%D&P%E&J"
  "%D&D%A&>%<&;%5&:%/&;#3$W&>$T&D$S&J$T&P$W&V$]&Y$d&Z$j&Y$o&V$s&P$t&J$s&D$o&>$j&;$d&:$]&;%I$i&#A$]$1$P$:$F$E$A$S$?$e$?%~$A&%$T&%$W%~$W$d$Y$T$b$I$n$A$}$?%"
  "0$A%<$I%D$T%G$d%G%~%I&%%]&%%`%~%`$e%^$S%W$E%N$:%A$1%2$,$}$*$l$,#3%,&>%)&D%(&J%)&P%,&V%1&Y%8&Z%>&Y%C&V%G&P%H&J%G&D%C&>%>&;%8&:%1&;#3$Z&>$V&D$U&J$V&P$Z&"
  "V$`&Y$f&Z$m&Y$r&V$u&P$v&J$u&D$r&>$m&;$f&:$`&;%Q$I'#J%,%M%6%F%=%>%B%4%C%(%C$.%A$,%.$,%+$.%+$8%*$8$v$.$a$*$O$,$B$3$9$?$6$P$9$b$C$o$S$x$j${%+${%+%&%*%0%%"
  "%7$y%<$m%=$d%<$[%9$V%5$S%.$P%,$<%/$:%1$?%>$J%I$Y%P$m%R${%Q#2$}$E%)$M%+$W%+$g%*$h$o$h$a$f$V$b$P$Z$N$Q$O$I$T$C$]$?$g$>$s$@#3$y%k$u%p$t%v$u%}$y&&$~&)%(&*"
  "%/&)%4&&%7%}%8%v%7%p%4%k%/%g%(%f$~%g#3$J%k$G%p$F%v$G%}$J&&$O&)$V&*$]&)$b&&$f%}$g%v$f%p$b%k$]%g$V%f$O%g%d$O'#;$Q$3$F$?$>$N$;$]$:$m$;$}$>%/$E%>$Q%I$a%P$"
  "s%R%(%P%6%I%B%>%I%/%M$}%N$m%M$]%I$N%B$?%6$3%($,$s$*$a$,#9%($D%.$K%3$T%5$`%5$z%3%(%/%1%(%8$|%<$r%=$h%<$`%8$Y%1$T%($R$z$R$`$T$T$Y$K$`$D$i$@$s$?$|$@#3$|%"
  "k$x%p$w%v$x%}$|&&%%&)%+&*%2&)%7&&%:%}%;%v%:%p%7%k%2%g%+%f%%%g#3$M%k$J%p$I%v$J%}$M&&$R&)$Y&*$`&)$e&&$i%}$j%v$i%p$e%k$`%g$Y%f$R%g%j$O&#B%1%P%C%P%F%N%F$."
  "%C$,%1$,%.$.%.$8%-$8$|$.$j$*$^$+$S$/$I$5$B$=$=$G$<$T$<%N$>%P$Q%P$T%N$T$[$U$O$Z$F$d$A$o$?$z$A%'$G%,$P%.$[%.%N#3$|%k$x%p$w%v$x%}$|&&%%&)%+&*%2&)%7&&%:%}"
  "%;%v%:%p%7%k%2%g%+%f%%%g#3$M%k$J%p$I%v$J%}$M&&$R&)$Y&*$`&)$e&&$i%}$j%v$i%p$e%k$`%g$Y%f$R%g%L$U$#[$>$.$>%N$A%e$L%u$^&$$t&'%.&$%?%v%J%g%N%S%M%G%I%=%B%5%"
  "9%/%9%.%C%(%J$z%O$m%P$_%L$I%A$9%/$/$r$,$e$,$c$.$c$>$e$@$t$@%%$C%0$I%6$S%8$a%6$n%0$x%'%#$w%%$j%%$g%'$g%5$j%8$w%8%&%:%/%?%4%G%6%R%4%^%/%g%%%m$u%n$i%m$_%"
  "g$X%^$V%P$V$.$S$,$@$,%V$N&#E%J$e%H$c$S$c$R$b$T$T$X$K$`$D$i$@$u$?%)$C%5$N%9$O%G$E%G$B%?$8%4$0%&$+$s$*$b$,$S$2$H$;$@$H$<$Y$:$m$;$}$=%-$D%<$O%H$_%P$q%R%+"
  "%O%:%F%D%6%I$}#0$_%8$X%2$T%*$R$x$S$w%1$w%2$x%1%(%-%1%'%8${%<$q%=$g%<#-$c%b$c%d$r&#$u&%%*&%%,&$%+%~$v%c$s%a$e%a%U$N&#E%J$e%H$c$S$c$R$b$T$T$X$K$`$D$i$@$"
  "u$?%)$C%5$N%9$O%G$E%G$B%?$8%4$0%&$+$s$*$b$,$S$2$H$;$@$H$<$Y$:$m$;$}$=%-$D%<$O%H$_%P$q%R%+%O%:%F%D%6%I$}#0$_%8$X%2$T%*$R$x$S$w%1$w%2$x%1%(%-%1%'%8${%<$"
  "q%=$g%<#-$y%b$w%a$j%a$g%c$T%~$T&$$V&%$g&%$k&#$y%d$y$'%#;$G%O$>%U$8%_$4%h$2%s$4%~$8&,$>&4$G&;$P&?$[&@$g&?$q&;$z&4%$&,%(%~%)%s%(%h%$%_$z%U$q%O$g%K$[%I$P"
  "%K#3$n%b$s%j$u%s$s%}$n&)$f&.$[&0$R&.$J&)$D%}$B%s$D%j$J%b$R%[$[%Y$f%[%$#Z$#3$<$h$9$m$8$t$9$z$<%#$A%'$H%($N%'$S%#$V$z$X$t$V$m$S$h$N$e$H$d$A$e$r%A&#;$i$6"
  "$U$C$H$V$?$m$<%)$?%A$H%V$U%j$i%w%#&$%;&'%S&$%j%w%}%j&/%V&8%A&;%)&8$m&/$V%}$C%j$6%S$-%;$*%#$-#;%b$D%q$O%|$_&'$q&*%)&'%<%|%N%q%^%b%i%O%p%;%r%'%p$q%i$c%^"
  "$V%N$O%<$M%)$O$q$V$_$c$O$q$D%'$=%;$:%O$=#C%'$_$}$h${$s${%;$}%F%'%N%0%S%;%U%G%S%P%N%V%F%X%;%V%9%M%9%K%<%F%E%;%I%1%F%-%<%-$q%1$h%;$d%F$h%K$q%M$t%V$t%X$r"
  "%V$g%P$_%G$Y%;$W%0$Y$H$h$#m%@$F%F$N%I$X%L$Z%`$W%b$T%[$B%P$5%@$-%+$*$x$+$k$0$`$8$W$C$R$O$P$_$P$o$>$o$<$r$<$z$>$}$P$}$P%0$>%0$<%3$<%;$>%=$P%=$P%N$R%^$W%"
  "j$`%u$k%}$x&%%+&'%@&$%P%x%]%j%b%W%`%U%L%R%K%R%I%T%F%_%@%g%7%m%+%n${%l$r%f$l%[$i%O$i%?$k%=%G%=%I%;%G%2%D%0$k%0$i%/$i$~$k$}%?$}%A$z%>$q%;$o$k$o$i$n$i$^$"
  "l$Q$r$G${$A%+$?%7$@";

struct UiGlyph{ float advance=0; int firstPoint=0,firstContour=0,contours=0,firstBand=0,bands=0; };
struct UiBand{ float y0,y1,l0,r0,l1,r1; };
struct UiFont{ UiGlyph glyph[256]; v2 point[4200],normal[4200]; short contour[320]; UiBand band[4200]; };
static UiFont uiFont;
static bool uiFontOk=false;
static float uiWt=.98f;
const float uiFontUnit=.004f,uiFontEm=1.03f;

static int uiFontBands(int firstPoint,int firstContour,int contours,UiBand*out,int room){
  static float ys[256]; int n=0,p=firstPoint,count=0;
  for(int c=0;c<contours;c++)for(int k=0;k<uiFont.contour[firstContour+c]&&n<256;k++)ys[n++]=uiFont.point[p++].y;
  std::sort(ys,ys+n); n=(int)(std::unique(ys,ys+n)-ys);
  for(int b=0;b+1<n;b++){
    struct Cross{float top,bottom;} cross[24]; int m=0; float a=ys[b],z=ys[b+1]; p=firstPoint;
    for(int c=0;c<contours;c++){ int len=uiFont.contour[firstContour+c];
      for(int k=0;k<len;k++){ v2 s=uiFont.point[p+k],e=uiFont.point[p+(k+1)%len]; if(s.y>e.y)std::swap(s,e);
        if(s.y<=a&&e.y>=z&&e.y>s.y&&m<24){ float d=(e.x-s.x)/(e.y-s.y); cross[m++]={s.x+d*(a-s.y),s.x+d*(z-s.y)}; } }
      p+=len; }
    std::sort(cross,cross+m,[](const Cross&l,const Cross&r){return l.top+l.bottom<r.top+r.bottom;});
    for(int k=0;k+1<m&&count<room;k+=2)out[count++]={a,z,cross[k].top,cross[k+1].top,cross[k].bottom,cross[k+1].bottom};
  }
  return count;
}

static void uiFontInit(){
  uiFontOk=true; const char*s=uiFontData; int points=0,contours=0,bands=0;
  auto digit=[&]{int c=(uint8_t)*s++;return c>92?c-36:c-35;};
  auto number=[&]{int hi=digit();return hi*91+digit();};
  while(*s){
    UiGlyph&g=uiFont.glyph[number()&255]; g.advance=number()*uiFontUnit; g.firstPoint=points; g.firstContour=contours; g.contours=digit();
    for(int c=0;c<g.contours;c++){
      int n=number(),first=points; uiFont.contour[contours++]=(short)n;
      for(int k=0;k<n;k++){ float x=(float)(number()-100); uiFont.point[points++]={x*uiFontUnit,-(float)(number()-100)*uiFontUnit}; }
      for(int k=0;k<n;k++){
        v2 a=uiFont.point[first+(k+n-1)%n],b=uiFont.point[first+k],e=uiFont.point[first+(k+1)%n],d0=norm(b-a),d1=norm(e-b),m=norm(d0+d1);
        v2 out{m.y,-m.x}; uiFont.normal[first+k]=out/std::max(.45f,dot(m,d0));
      }
    }
    g.firstBand=bands; g.bands=uiFontBands(g.firstPoint,g.firstContour,g.contours,uiFont.band+bands,4200-bands); bands+=g.bands;
  }
  uiFont.glyph[' '].advance=.23f;
}

static int uiNextChar(const char*&s){
  int c=(uint8_t)*s; if(!c)return -1; s++;
  if(c<128)return c<33?' ':c;
  int d=(uint8_t)*s; if(d)s++;
  if(c==0xC3)return 0xC0|(d&63);
  if(c==0xC2)return 0x80|(d&63);
  int e=(uint8_t)*s; while((*s&0xC0)==0x80)s++;
  if(c==0xE2&&d==0x82&&e==0xAC)return 0x80;
  if(c==0xE2&&d==0x80)return e==0x93||e==0x94?'-':e==0x98||e==0x99?'\'':e>=0x9C&&e<=0x9E?'"':' ';
  return ' ';
}

static float uiTextW(float px,const char*s){
  if(!uiFontOk)uiFontInit(); float w=0; for(int c;(c=uiNextChar(s))>=0;)w+=uiFont.glyph[c].advance; return w*px*uiFontEm;
}

static void uiGlyphDraw(const UiGlyph&g,v2 at,float em,float grow,uint32_t c){
  uint32_t clear=c&0xffffff;
  for(int k=0;k<g.bands;k++){ const UiBand&b=uiFont.band[g.firstBand+k]; float y0=at.y+b.y0*em,y1=at.y+b.y1*em;
    uiQuad4({at.x+b.l0*em,y0,0,0,c},{at.x+b.r0*em,y0,0,0,c},{at.x+b.r1*em,y1,0,0,c},{at.x+b.l1*em,y1,0,0,c}); }
  int first=g.firstPoint;
  for(int k=0;k<g.contours;k++){ int n=uiFont.contour[g.firstContour+k];
    for(int j=0;j<n;j++){ int i=first+j,o=first+(j+1)%n; v2 a=at+uiFont.point[i]*em,b=at+uiFont.point[o]*em,na=uiFont.normal[i],nb=uiFont.normal[o];
      v2 a0=a-na*.3f,b0=b-nb*.3f,a1=a+na*grow,b1=b+nb*grow,a2=a1+na*.9f,b2=b1+nb*.9f;
      if(grow>.05f)uiQuad4({a0.x,a0.y,0,0,c},{b0.x,b0.y,0,0,c},{b2.x,b2.y,0,1,c},{a2.x,a2.y,0,1,c});
      else uiQuad4({a0.x,a0.y,0,0,c},{b0.x,b0.y,0,0,c},{b2.x,b2.y,0,0,clear},{a2.x,a2.y,0,0,clear}); }
    first+=n; }
}

int uiText(float x,float y,float px,uint32_t col,const char*s,int al){
  if(!s||px<1)return 0; float w=uiTextW(px,s),em=px*uiFontEm; if(al==1)x-=w*.5f; else if(al==2)x-=w;
  float grow=std::max(0.f,uiWt-.98f)*.045f*px; y+=px*.86f;
  for(int c;(c=uiNextChar(s))>=0;){ const UiGlyph&g=uiFont.glyph[c]; uiGlyphDraw(g,{x,y},em,grow,col); x+=g.advance*em; }
  return (int)ceilf(w);
}
static int uiFit(float x,float y,float px,uint32_t c,const char*s,int al,float maxW){ float w=uiTextW(px,s); if(w>maxW){float p=px*maxW/w;y+=(px-p)*.5f;px=p;} return uiText(x,y,px,c,s,al); }
static void uiBold(float x,float y,float px,uint32_t c,const char*s,int al=0){ float o=uiWt; uiWt=1.35f; uiText(x,y,px,c,s,al); uiWt=o; }

enum{UI_JUMP,UI_BOARD,UI_OLLIE,UI_BRAKE,UI_DOOR,UI_U,UI_BOTTLE,UI_PAUSE,UI_WHEEL,UI_BIKE,UI_SCOOT,UI_CAR,UI_TRAM,UI_BOAT};
static void uiIcon(int k,float x,float y,float r,uint32_t c){ float w=r*.15f;
  auto board=[&](float y){ v2 p[6]={{x-r,y-r*.28f},{x-r*.8f,y-r*.06f},{x-r*.55f,y},{x+r*.55f,y},{x+r*.8f,y-r*.06f},{x+r,y-r*.28f}}; uiStroke(p,6,w,c); uiDisc(x-r*.5f,y+r*.33f,r*.19f,c); uiDisc(x+r*.5f,y+r*.33f,r*.19f,c); };
  auto chev=[&](float y,float s){ v2 p[3]={{x-s,y+s},{x,y},{x+s,y+s}}; uiStroke(p,3,w,c); };
  switch(k){
    case UI_JUMP: chev(y-r*.8f,r*.62f); uiLine(x,y-r*.75f,x,y+r*.45f,w,c); uiLine(x-r*.6f,y+r*.85f,x+r*.6f,y+r*.85f,w,c); break;
    case UI_BOARD: board(y+r*.05f); break;
    case UI_OLLIE: board(y+r*.45f); chev(y-r*.85f,r*.38f); uiLine(x,y-r*.8f,x,y-r*.05f,w,c); break;
    case UI_BRAKE: uiRing(x,y,r*.62f,w,c); uiLine(x,y-r*.28f,x,y+r*.06f,w,c); uiDisc(x,y+r*.3f,w*.6f,c); uiArc(x,y,r,-.8f,.8f,w,c); uiArc(x,y,r,PI-.8f,PI+.8f,w,c); break;
    case UI_DOOR:{ v2 p[4]={{x-r*.5f,y-r*.85f},{x+r*.45f,y-r*.85f},{x+r*.45f,y+r*.85f},{x-r*.5f,y+r*.85f}}; uiStroke(p,4,w,c,true); uiDisc(x+r*.12f,y+r*.05f,w*.6f,c); break; }
    case UI_U:{ uiPanel(x-r*.9f,y-r*.9f,r*1.8f,r*1.8f,r*.25f,uiA(uiU8,(c>>24)/255.f)); uiBold(x,y-r*.78f,r*1.55f,uiA(uiCream,(c>>24)/255.f),"U",1); break; }
    case UI_BOTTLE: uiPanel(x-r*.36f,y-r*.15f,r*.72f,r*1.1f,r*.16f,c); uiTri({x-r*.36f,y+r*.02f},{x-r*.13f,y-r*.45f},{x+r*.13f,y-r*.45f},c); uiTri({x-r*.36f,y+r*.02f},{x+r*.13f,y-r*.45f},{x+r*.36f,y+r*.02f},c); uiRect(x-r*.13f,y-r*.8f,r*.26f,r*.4f,c); uiPanel(x-r*.19f,y-r*.98f,r*.38f,r*.18f,r*.06f,c); uiRect(x-r*.36f,y+r*.25f,r*.72f,r*.34f,uiA(uiInk,(c>>24)/255.f*.7f)); break;
    case UI_PAUSE: uiLine(x-r*.35f,y-r*.55f,x-r*.35f,y+r*.55f,w*1.3f,c); uiLine(x+r*.35f,y-r*.55f,x+r*.35f,y+r*.55f,w*1.3f,c); break;
    case UI_BIKE:{ float a=r*.42f,y1=y+r*.35f; uiRing(x-r*.6f,y1,a,w*.9f,c); uiRing(x+r*.6f,y1,a,w*.9f,c); v2 p[5]={{x-r*.6f,y1},{x-r*.25f,y-r*.3f},{x+r*.35f,y-r*.3f},{x-r*.05f,y1},{x-r*.6f,y1}}; uiStroke(p,5,w*.9f,c); uiLine(x-r*.05f,y1,x-r*.32f,y-r*.5f,w*.9f,c); uiLine(x-r*.5f,y-r*.52f,x-r*.16f,y-r*.52f,w,c); v2 q[4]={{x+r*.6f,y1},{x+r*.32f,y-r*.4f},{x+r*.28f,y-r*.68f},{x+r*.55f,y-r*.68f}}; uiStroke(q,4,w*.9f,c); break; }
    case UI_SCOOT:{ uiRing(x-r*.6f,y+r*.62f,r*.2f,w,c); uiRing(x+r*.62f,y+r*.62f,r*.2f,w,c); v2 p[5]={{x-r*.35f,y+r*.5f},{x+r*.25f,y+r*.5f},{x+r*.45f,y+r*.3f},{x+r*.25f,y-r*.75f},{x-r*.1f,y-r*.75f}}; uiStroke(p,5,w,c); uiLine(x+r*.45f,y+r*.3f,x+r*.56f,y+r*.45f,w,c); break; }
    case UI_CAR:{ v2 p[8]={{x-r,y+r*.35f},{x-r,y-r*.05f},{x-r*.65f,y-r*.12f},{x-r*.35f,y-r*.55f},{x+r*.35f,y-r*.55f},{x+r*.65f,y-r*.1f},{x+r,y},{x+r,y+r*.35f}}; uiStroke(p,8,w,c,true); uiLine(x-r*.6f,y-r*.1f,x+r*.6f,y-r*.1f,w*.8f,c); uiDisc(x-r*.52f,y+r*.4f,r*.23f,c); uiDisc(x+r*.52f,y+r*.4f,r*.23f,c); break; }
    case UI_TRAM:{ v2 p[4]={{x-r*.55f,y-r*.55f},{x+r*.55f,y-r*.55f},{x+r*.55f,y+r*.55f},{x-r*.55f,y+r*.55f}}; uiStroke(p,4,w,c,true); uiLine(x-r*.55f,y+r*.05f,x+r*.55f,y+r*.05f,w*.8f,c); uiDisc(x-r*.28f,y+r*.3f,w*.55f,c); uiDisc(x+r*.28f,y+r*.3f,w*.55f,c); uiLine(x-r*.3f,y-r*.95f,x+r*.3f,y-r*.95f,w*.8f,c); uiLine(x,y-r*.95f,x,y-r*.55f,w*.8f,c); uiLine(x-r*.35f,y+r*.65f,x-r*.55f,y+r*.95f,w*.8f,c); uiLine(x+r*.35f,y+r*.65f,x+r*.55f,y+r*.95f,w*.8f,c); break; }
    case UI_BOAT:{ v2 p[4]={{x-r,y+r*.1f},{x+r,y+r*.1f},{x+r*.65f,y+r*.55f},{x-r*.7f,y+r*.55f}}; uiStroke(p,4,w,c,true); v2 q[4]={{x-r*.55f,y+r*.1f},{x-r*.55f,y-r*.4f},{x+r*.4f,y-r*.4f},{x+r*.55f,y+r*.1f}}; uiStroke(q,4,w,c); uiLine(x-r*.9f,y+r*.9f,x+r*.9f,y+r*.9f,w*.7f,c); break; }
    case UI_WHEEL: uiRing(x,y,r*.85f,w,c); uiDisc(x,y,r*.22f,c); uiLine(x-r*.8f,y,x+r*.8f,y,w*.8f,c); uiLine(x,y,x,y+r*.8f,w*.8f,c); break; } }


struct UiBtn{ float x,y,w,h; };
static int uiRole[10]; static v2 uiLast[10]; static bool uiFired[10]; static v2 uiAcc[10]; static int uiStick=-1; static v2 uiStickO,uiStickP,uiLookQ; static float uiSteerV=0;
static double uiT0=0,uiRadT=-9,uiHornT=-9,uiTouchT=0; static int uiPrevState=-1,uiResume=GS_PLAY; static float uiDt=.016f;

enum{UR_NONE,UR_STICK,UR_LOOK,UR_ACT,UR_USE,UR_BOARD,UR_PAUSE,UR_PEDAL,UR_DEAD,UR_CAM,UR_SHUT,UR_MAP,UR_WHEEL,UR_HB,UR_RADIO,UR_LEVER};
static bool uiCar(){return gState==GS_PLAY&&gPl.mode==MD_VEHICLE&&!trRiding();}
static float uiR(){return gW-gInsetR;}
static v2 uiPauseC(){float s=uiS();return{uiR()-38*s,38*s};}
static v2 uiShutC(){float s=uiS();return{uiR()-74*s,gH*.5f};}
static v2 uiMiniC(){float s=uiS();return{gInsetL+60*s,58*s};}
static bool uiHas(const char*h,const char*n){ for(;*h;h++){int i=0;while(n[i]&&(h[i]|32)==(n[i]|32))i++;if(!n[i])return true;} return false; }
static int uiRideIcon(){ const char*p=gPrompt; return uiHas(p,"tram")?UI_TRAM:uiHas(p,"boat")||uiHas(p,"schiff")?UI_BOAT:uiHas(p,"scooter")||uiHas(p,"roller")||uiHas(p,"vespa")?UI_SCOOT:uiHas(p,"bike")||uiHas(p,"bicycle")||uiHas(p,"rad")?UI_BIKE:UI_CAR; }
struct UiAction{ char name[64]; UiBtn box; bool on; };
static UiAction uiAction(){
  UiAction a{}; float s=uiS(); int icon=uiRideIcon(); a.on=gPrompt[0]&&!gCamMode&&!(uiCar()&&gPl.veh>=0&&fabsf(vehSpeed(gPl.veh))>2.3f);
  if(!strncmp(gPrompt,"Take ",5))snprintf(a.name,64,"%s %s",icon==UI_BIKE||icon==UI_SCOOT||icon==UI_TRAM?"Ride":icon==UI_BOAT?"Sail":"Drive",gPrompt+5); else snprintf(a.name,64,"%s",gPrompt);
  float w=std::min(uiTextW(17*s,a.name)+74*s,gW*.42f); a.box={gW*.5f-w*.5f,gH-76*s,w,54*s}; return a;
}
static bool uiIn(const UiBtn&b,float x,float y){return x>=b.x&&x<=b.x+b.w&&y>=b.y&&y<=b.y+b.h;}
const int uiMD[13]={0,31,59,90,120,151,181,212,243,273,304,334,365};
static void uiDoy(int d,int&m,int&day){ d=std::clamp(d,0,364); m=1; while(m<12&&d>=uiMD[m])m++; day=d-uiMD[m-1]+1; }
static int uiDoyOf(int m,int d){ return std::min(364,uiMD[std::clamp(m,1,12)-1]+std::min(d,uiMD[std::clamp(m,1,12)]-uiMD[std::clamp(m,1,12)-1])-1); }
static float uiNoon(int d){ float b=2*PI*(d-81)/364.f,E=9.87f*sinf(2*b)-7.53f*cosf(b)-1.5f*sinf(b); return 12.106f-E/60+(d>=87&&d<298?1:0); }
static float uiEl(int d,float h){ const float la=52.51f*PI/180; float de=-23.44f*PI/180*cosf(2*PI*(d+11)/365.25f); return asinf(sinf(la)*sinf(de)+cosf(la)*cosf(de)*cosf((h-uiNoon(d))*PI/12))*180/PI; }
static float uiHalf(int d){ const float la=52.51f*PI/180; float de=-23.44f*PI/180*cosf(2*PI*(d+11)/365.25f); return acosf(clampf((-.01454f-sinf(la)*sinf(de))/(cosf(la)*cosf(de)),-1,1))*12/PI; }
static void uiBurst(v2 p,int k,v2 d);
struct UiSp{ float x=0,v=0; void to(float t,float k,float c){ float h=uiDt*.25f; for(int i=0;i<4;i++){v+=((t-x)*k-v*c)*h;x+=v*h;} } };
static void uiCrit(UiSp&q,float t,float w,float dt){ float d=q.x-t,j=q.v+w*d,e=expf(-w*dt); q.x=t+(d+j*dt)*e; q.v=(q.v-w*j*dt)*e; }
static UiSp uiMvX,uiMvY,uiJmp,uiJmpUp,uiStepS; static float uiJmpC=0,uiGasHold=0; static double uiJmpT0=0,uiGasT=-9,uiAirT=-9; static int uiJmpN=0; static bool uiJmpOn=false,uiAirUi=false,uiVFly=false,uiLk[10]; static v2 uiAirF{0,0},uiLast2{0,0};
static v2 uiJmpP(){float s=uiS();return{uiR()-96*s,gH-96*s};} static v2 uiStepC(){float s=uiS();return{uiR()-188*s,gH-56*s};}
static void uiPopJ(){ uiJmpUp.v=15; uiJmpOn=false; uiJmpC=0; plHaptic(HP_POP); uiBurst(uiJmpP(),1,{0,-1}); }
void uiJumpViz(float charge,bool released){ if(released){uiPopJ();return;} if(charge>0||uiJmpC==0){uiJmpC=std::max(uiJmpC,saturate(charge));uiJmpOn=charge>0||uiJmpOn;} }
static UiSp uiRotS,uiSlide,uiGasS,uiBrkS,uiHbS,uiBellS,uiRadS,uiLevS,uiBdS,uiBdF; static int uiVcP=0; static float uiRotT=0,uiLev=0,uiRadA=0,uiCrank=0,uiMapR=40; static double uiT[10],uiCrT[10],uiUseT=-9,uiTapT=-9,uiPopT=0,uiTapGas=-9; static bool uiStill[10],uiTokOn=false,uiMapOn=false,uiHbP,uiGasP,uiBrkP; static v2 uiTok,uiMapQ;
struct UiFx{v2 p;double t;int k;v2 d;}; static UiFx uiFxs[8]; static int uiFxN=0; static void uiBurst(v2 p,int k,v2 d){uiFxs[uiFxN++&7]={p,plNow(),k,d};}
static int uiVc(){ if(!uiCar()||gPl.veh<0)return 0; int k=vehKind(gPl.veh); return k<=VK_CARGO?2:k<=VK_MOTORBIKE?3:k==VK_TRAM?4:k==VK_BOAT?5:1; }
static v2 uiHubC(int vc){float s=uiS();return vc==1||vc==5?v2{gInsetL+128*s,gH-10*s}:v2{gInsetL+126*s,gH-46*s};} static v2 uiHbC(){float s=uiS();return{uiR()-42*s,gH-186*s};} static v2 uiRadC2(){float s=uiS();return{gInsetL+36*s,gH-150*s};}
static bool uiProj(v3 p,v2&o){ v3 f=norm(gCam.at-gCam.eye),r=norm(cross(f,v3{0,1,0})),u=cross(r,f),e=p-gCam.eye; float z=dot(e,f),k=gH*.5f/tanf(gCam.fov*.5f),X=dot(e,r)*k,Y=-dot(e,u)*k; bool in=z>.3f; if(in){X/=z;Y/=z;}else{float l=std::max(1.f,len(v2{X,Y}));X*=gW/l;Y*=gH/l;} o={gW*.5f+X,gH*.5f+Y}; return in; }
static v2 uiTokPos(bool&on){ float s=uiS(); on=gPrompt[0]&&!uiVc()&&!trRiding()&&!gCamMode; v2 q{gW*.5f,gH*.66f}; if(!on)return q; if(gState!=GS_SHOP)uiProj(gPromptPos,q); return{clampf(q.x,gInsetL+44*s,uiR()-44*s),clampf(q.y,56*s,gH-96*s)}; }
static void uiShadow(float x,float y,float w,float h,float r,float sp,float a){ v2 in[25],ou[25]; int n=0; const v2 c[4]={{x+w-r,y+r},{x+w-r,y+h-r},{x+r,y+h-r},{x+r,y+r}}; for(int k=0;k<4;k++)for(int j=0;j<6;j++){float t=(k-1+j/5.f)*PI*.5f;v2 d{cosf(t),sinf(t)};in[n]=c[k]+d*(r-1);ou[n++]=c[k]+d*(r+sp);} in[24]=in[0];ou[24]=ou[0]; uint32_t A=rgba8(8,8,14,(int)(a*255)),Z=rgba8(8,8,14,0),M=rgba8(8,8,14,(int)(a*80));
  for(int i=0;i<24;i++){ v2 p=in[i],q=in[i+1],p1=lerp(in[i],ou[i],.45f),q1=lerp(in[i+1],ou[i+1],.45f),p2=ou[i],q2=ou[i+1]; uiQuad4({p.x,p.y,0,0,A},{q.x,q.y,0,0,A},{q1.x,q1.y,0,0,M},{p1.x,p1.y,0,0,M}); uiQuad4({p1.x,p1.y,0,0,M},{q1.x,q1.y,0,0,M},{q2.x,q2.y,0,0,Z},{p2.x,p2.y,0,0,Z}); } }
extern const uint32_t uiDark=rgb(16,17,23);
static void uiShText(float x,float y,float px,uint32_t c,const char*t,int al=0,bool b=false){ float a=(c>>24)/255.f,o=px*.045f; auto f=[&](float X,float Y,uint32_t k){if(b)uiBold(X,Y,px,k,t,al);else uiText(X,Y,px,k,t,al);}; float w0=uiWt; if(!b)uiWt=w0+1.15f; f(x,y+o*.6f,rgba8(8,8,14,(int)(b?120*a:120*a))); uiWt=w0; f(x,y,c); }
static void uiBack(float a){ uiGrad(0,0,gW,gH,uiA(rgb(13,15,22),a),uiA(rgb(40,33,38),a)); }
static void uiMoon(float x,float y,float r,float p,uint32_t c){ float sg=1; if(p>.5f){p=1-p;sg=-1;} float k=cosf(2*PI*p); v2 a{},b{}; for(int i=0;i<=16;i++){float t=(i/16.f-.5f)*PI,cs=cosf(t),sn=sinf(t);v2 A{x+sg*cs*r,y+sn*r},B{x+sg*k*cs*r,y+sn*r};if(i){uiTri(a,A,B,c);uiTri(a,B,b,c);}a=A;b=B;} }
static void uiGlow(float x,float y,float r,uint32_t c,float a){ uint32_t A=uiA(c,a),Z=uiA(c,0); for(int i=0;i<24;i++){float t=i*PI/12,u=t+PI/12;UiV*q=uiRes(3);q[0]={x,y,0,0,A};q[1]={x+cosf(t)*r,y+sinf(t)*r,0,0,Z};q[2]={x+cosf(u)*r,y+sinf(u)*r,0,0,Z};} }
static int uiWxNow(){ const World&w=gWorld; return w.snow>.08f?WX_SNOW:w.rain>.75f&&w.cloud>.8f&&w.wind>9?WX_STORM:w.rain>.3f?WX_RAIN:w.rain>.05f?WX_DRIZZLE:w.fog>.4f?WX_FOG:w.cloud>.75f?WX_OVERCAST:w.cloud>.25f?WX_CLOUDY:WX_CLEAR; }
static void uiWxIcon(int k,float x,float y,float r,uint32_t c,bool night){ float T=(float)fmod(plNow(),600),w=r*.13f; auto cloud=[&](float x,float y,float r,uint32_t c){uiDisc(x-r*.45f,y+r*.08f,r*.32f,c);uiDisc(x+r*.02f,y-r*.16f,r*.46f,c);uiDisc(x+r*.5f,y+r*.06f,r*.34f,c);uiPanel(x-r*.6f,y+r*.02f,r*1.3f,r*.38f,r*.19f,c);};
  auto sun=[&](float x,float y,float r){ if(night){uiMoon(x,y,r*.7f,.18f,c);return;} uiDisc(x,y,r*.42f,uiYel); for(int i=0;i<8;i++){float a=T*.25f+i*PI/4;uiLine(x+cosf(a)*r*.66f,y+sinf(a)*r*.66f,x+cosf(a)*r*.9f,y+sinf(a)*r*.9f,w,uiYel);} };
  uint32_t g=shade(c,.72f),bl=rgb(140,190,235); switch(k){ case WX_CLEAR:sun(x,y,r);break; case WX_CLOUDY:sun(x+r*.35f,y-r*.3f,r*.75f);cloud(x-r*.1f+sinf(T*.8f)*r*.06f,y+r*.2f,r*.9f,c);break; case WX_OVERCAST:cloud(x+r*.25f-sinf(T*.6f)*r*.06f,y-r*.22f,r*.8f,g);cloud(x-r*.1f,y+r*.2f,r*.95f,c);break;
    case WX_DRIZZLE:case WX_RAIN:case WX_STORM:{ cloud(x,y-r*.25f,r,k==WX_DRIZZLE?c:g); int n=k==WX_DRIZZLE?2:4; for(int i=0;i<n;i++){float f=T*(k==WX_DRIZZLE?.9f:1.8f)+i*.37f;f-=floorf(f);if(k==WX_STORM&&(i==1||i==2))continue;float X=x+(i-(n-1)*.5f)*r*.34f-f*r*.12f,Y=y+r*(.25f+f*.5f);uiLine(X,Y,X-r*.05f,Y+r*(k==WX_DRIZZLE?.08f:.2f),w*.9f,uiA(bl,1-f*f));}
      if(k==WX_STORM){v2 p[4]={{x+r*.12f,y+r*.1f},{x-r*.14f,y+r*.5f},{x+r*.1f,y+r*.5f},{x-r*.1f,y+r*.95f}};uiStroke(p,4,w*1.2f,uiA(uiYel,.65f+.35f*sinf(T*7)));} break; }
    case WX_FOG:for(int i=0;i<4;i++){float o=sinf(T*.7f+i*1.7f)*r*.14f,l=r*(i&1?.6f:.8f);uiLine(x-l+o,y+(i-1.5f)*r*.4f,x+l+o,y+(i-1.5f)*r*.4f,w,uiA(c,.55f+.12f*i));}break;
    default:cloud(x,y-r*.25f,r,c);for(int i=0;i<5;i++){float f=T*.4f+i*.41f;f-=floorf(f);uiDisc(x+(i-2)*r*.3f+sinf(T*1.5f+i)*r*.08f,y+r*(.25f+f*.65f),r*.085f,uiA(uiCream,1-f*f));} } }
static uint32_t uiMix(uint32_t a,uint32_t b,float t){ return rgba8((int)lerp(a&255,b&255,t),(int)lerp((a>>8)&255,(b>>8)&255,t),(int)lerp((a>>16)&255,(b>>16)&255,t),(int)lerp(a>>24,b>>24,t)); }
static uint32_t uiSkyC(float e){ const float k[7]={-30,-12,-5,0,6,20,65}; const uint32_t c[7]={rgb(30,36,70),rgb(48,58,112),rgb(120,92,150),rgb(236,128,88),rgb(250,190,120),rgb(150,196,232),rgb(104,170,232)}; if(e<=k[0])return c[0]; for(int i=0;i<6;i++)if(e<k[i+1])return uiMix(c[i],c[i+1],(e-k[i])/(k[i+1]-k[i])); return c[6]; }
static void uiX(v2 p){ float s=uiS(),d=6*s; uiDisc(p.x,p.y,18*s,uiA(uiDark,.45f)); uiLine(p.x-d,p.y-d,p.x+d,p.y+d,1.8f*s,uiCream); uiLine(p.x-d,p.y+d,p.x+d,p.y-d,1.8f*s,uiCream); }
static void uiFade(int from,float a){ for(int i=from;i<uiN;i++)uiBuf[i].rgba=uiA(uiBuf[i].rgba,a); }
static void uiXf(int from,v2 c,float a,float k,v2 o={0,0}){ float C=cosf(a)*k,S=sinf(a)*k; for(int i=from;i<uiN;i++){float x=uiBuf[i].x-c.x,y=uiBuf[i].y-c.y;uiBuf[i].x=c.x+o.x+x*C-y*S;uiBuf[i].y=c.y+o.y+x*S+y*C;} }
static void uiOrb(float x,float y,float r,uint32_t l,uint32_t d){ uiDisc(x,y,r,d); r*=.965f; v2 h{x-r*.3f,y-r*.36f}; for(int i=0;i<28;i++){float a=i*PI/14,b=a+PI/14;UiV*q=uiRes(3);q[0]={h.x,h.y,0,0,l};q[1]={x+cosf(a)*r,y+sinf(a)*r,0,0,d};q[2]={x+cosf(b)*r,y+sinf(b)*r,0,0,d};} }
static void uiQ(v2 a,v2 b,v2 c,v2 d,uint32_t t,uint32_t u){ uiQuad4({a.x,a.y,0,0,t},{b.x,b.y,0,0,t},{c.x,c.y,0,0,u},{d.x,d.y,0,0,u}); }
const uint32_t uiLe=rgb(58,42,34),uiLd=rgb(22,17,16),uiMe=rgb(206,208,212),uiMd=rgb(84,88,96),uiBr=rgb(236,196,110),uiBd=rgb(120,82,34),uiWo=rgb(168,112,62),uiWd2=rgb(84,50,28);

extern int mnArea;
#ifdef SPATI_MACAPP
extern bool macHit[256];
#endif
enum MenuSection{MS_PLAY,MS_YOU,MS_WORLD,MS_SETTINGS,MS_MEMORIES,MS_COUNT};
enum MenuKind{MK_RAIL,MK_PRIMARY,MK_PLACE,MK_SWITCH,MK_CHIP,MK_SLIDER,MK_WEATHER,MK_SWATCH,MK_BUTTON,MK_LABEL,MK_CLOCK,MK_STAT,MK_LINE};
enum MenuAct{MA_NONE,MA_SECTION,MA_CONTINUE,MA_PLACE,MA_HOUR,MA_DATE,MA_WEATHER,MA_LIVE,MA_SOUND,MA_FUN,MA_GRAPHICS,MA_RATE,MA_CAMERA,MA_PAGE,MA_LOOKTAB,MA_LOOK,MA_RANDOM,MA_DONE,MA_ALBUM,MA_PHOTO};
enum UiKey{UK_LEFT,UK_RIGHT,UK_UP,UK_DOWN,UK_OK};
struct MenuItem{ float x,y,w,h; MenuKind kind; MenuAct act; int arg,value; bool on,scrolls; const char*title,*note; };
struct MenuFrame{ float s,railX,railW,x,y,w,h,innerX,innerW,top,bottom; bool compact; };
struct Menu{
  int section=MS_PLAY,page=0,lookTab=0,base=GS_MENU;
  int focus=-1,pressed=-1,grab=-1,finger=-1;
  bool keys=false,dragging=false;
  float open=0,age=1,scroll=0,scrollMax=0,glide=0,pinch=0,orbit=0,zoom=0,zoomTo=0,dt=.016f;
  float knob[128]{};
  float hour=12; int day=0,weather=WX_LIVE; double sent=0; bool unsent=false;
  uint32_t seed=1;
  char text[6][64]{};
  MenuItem item[128]; int n=0;
};
static Menu gMenu;
static UiSp uiPress;

const uint32_t mnuText=rgb(247,245,239),mnuDim=rgb(196,197,202),mnuGlass=rgba8(17,19,25,214),mnuFill=rgba8(255,255,255,24),mnuAccent=rgb(255,206,72),mnuOnAccent=rgb(28,23,12);
static const char*const mnuSections[MS_COUNT]={"Play","You","World","Settings","Memories"};
static const char*const mnuPlaces[PL_COUNT]={"Museum Island","Alexanderplatz","Kottbusser Tor","Schönhauser Allee","Fischerinsel","Auto explore","Tempelhofer Feld","Siegessäule","Brandenburger Tor"};
static const int mnuPlaceOrder[PL_COUNT]={PL_TEMPELHOF,PL_SIEGESSAEULE,PL_BRANDENBURG,PL_ISLAND,PL_ALEX,PL_KOTTI,PL_SCHOENHAUSER,PL_INSEL,PL_TOUR};
static const char*const mnuWeather[WX_COUNT]={"Live","Clear","Cloudy","Overcast","Drizzle","Rain","Storm","Fog","Snow"};
static const char*const mnuMonths[12]={"January","February","March","April","May","June","July","August","September","October","November","December"};

static bool menuShown(int state){ return state==GS_MENU||state==GS_PAUSE||state==GS_LOOK||state==GS_WORLD; }
static int menuState(){ return gMenu.section==MS_YOU?GS_LOOK:gMenu.section==MS_WORLD?GS_WORLD:gMenu.base; }
static bool menuActs(const MenuItem&i){ return i.act!=MA_NONE; }

static MenuFrame menuFrame(){
  MenuFrame f; float s=f.s=uiS(),left=gInsetL+16*s,right=uiR()-16*s,top=16*s,height=gH-32*s;
  f.compact=right-left<640*s; f.railX=left; f.railW=(f.compact?84:164)*s; f.x=left+f.railW+12*s; f.w=right-f.x; f.y=top; f.h=height;
  if(gMenu.section==MS_YOU){
    if(f.compact){ f.y=top+height*.46f; f.h=height*.54f; } else { float w=std::min(400*s,f.w*.62f); f.x=right-w; f.w=w; }
  } else if(f.w>880*s)f.w=880*s;
  f.innerX=f.x+20*s; f.innerW=f.w-40*s; f.top=f.y+(gMenu.section==MS_YOU?70:62)*s; f.bottom=f.y+f.h-14*s-(gMenu.section==MS_YOU?60*s:0);
  return f;
}

static MenuItem&menuAdd(MenuKind kind,MenuAct act,int arg,float x,float y,float w,float h,const char*title,const char*note=nullptr,bool on=false,int value=0){
  Menu&m=gMenu; MenuItem&i=m.item[std::min(m.n,127)]; if(m.n<127)m.n++; i={x,y,w,h,kind,act,arg,value,on,false,title,note}; return i;
}

struct MenuFlow{
  const MenuFrame&f; float x,y; 
  MenuFlow(const MenuFrame&frame):f(frame),x(frame.innerX),y(frame.top-gMenu.scroll){}
  void row(float h){ x=f.innerX; y+=h; }
  void put(MenuKind kind,MenuAct act,int arg,float w,float h,const char*title,const char*note=nullptr,bool on=false,int value=0){
    if(x>f.innerX&&x+w>f.innerX+f.innerW+1)row(h+8*f.s);
    menuAdd(kind,act,arg,x,y,w,h,title,note,on,value).scrolls=true; x+=w+8*f.s; }
  float cell(int columns)const{ return (f.innerW-(columns-1)*8*f.s)/columns; }
};

static void menuPlay(MenuFlow&flow){
  const MenuFrame&f=flow.f; float s=f.s; int here=std::clamp(mnArea,0,PL_COUNT-1);
  flow.put(MK_PRIMARY,MA_CONTINUE,0,f.innerW,58*s,gMenu.base==GS_MENU?"Start":"Continue",mnuPlaces[here]); flow.row(68*s);
  int columns=f.innerW>480*s?3:2,rows=(PL_COUNT+columns-1)/columns; float h=clampf((f.bottom-f.top-68*s-(rows-1)*8*s)/rows,58*s,124*s);
  for(int area:mnuPlaceOrder)flow.put(MK_PLACE,MA_PLACE,area,flow.cell(columns),h,mnuPlaces[area],nullptr,area==mnArea);
  flow.row(h);
}

static void menuYou(MenuFlow&flow){
  static const char*const tabs[5]={"Body","Hair","Outfit","Shoes","Extras"};
  static const int slots[5][6]={{LS_BODY,LS_SKIN,LS_FACE,-1,-1,-1},{LS_HAIR,LS_HAIRCOL,-1,-1,-1,-1},{LS_TOP,LS_TOPCOL,LS_LEGS,LS_LEGSCOL,-1,-1},{LS_SHOES,LS_SHOESCOL,-1,-1,-1,-1},{LS_HAT,LS_HATCOL,LS_EYEWEAR,LS_BAG,LS_BAGCOL,-1}};
  const MenuFrame&f=flow.f; float s=f.s,x=f.innerX,step=(f.innerW+6*s)/5;
  for(int k=0;k<5;k++)menuAdd(MK_CHIP,MA_LOOKTAB,k,x+k*step,f.y+12*s,step-6*s,44*s,tabs[k],nullptr,gMenu.lookTab==k);
  float half=(f.innerW-8*s)*.5f,foot=f.y+f.h-64*s;
  menuAdd(MK_BUTTON,MA_RANDOM,0,x,foot,half,50*s,"Surprise me"); menuAdd(MK_BUTTON,MA_DONE,0,x+half+8*s,foot,half,50*s,"Done",nullptr,true);
  for(int slot:slots[gMenu.lookTab]){
    if(slot<0)break; const LookSlot&info=lookSlot(slot);
    flow.put(MK_LABEL,MA_NONE,0,f.innerW,22*s,info.name); flow.row(24*s);
    for(int v=0;v<info.count;v++){ bool on=gLook.v[slot]==v;
      if(info.colour)flow.put(MK_SWATCH,MA_LOOK,slot,flow.cell(info.count<9?8:6),44*s,"",nullptr,on,v);
      else { const char*name=lookOption(slot,v); flow.put(MK_CHIP,MA_LOOK,slot,std::max(56*s,uiTextW(15*s,name)+28*s),44*s,name,nullptr,on,v); } }
    flow.row(54*s);
  }
}

static void menuWorld(MenuFlow&flow){
  const MenuFrame&f=flow.f; float s=f.s; Menu&m=gMenu; int month,day,minute=(int)(m.hour*60+.01f)%1440; uiDoy(m.day,month,day);
  float rise=uiNoon(m.day)-uiHalf(m.day),set=uiNoon(m.day)+uiHalf(m.day);
  snprintf(m.text[0],64,"%02d:%02d",minute/60,minute%60); snprintf(m.text[1],64,"%d %s",day,mnuMonths[month-1]);
  snprintf(m.text[2],64,"Sunrise %d:%02d, sunset %d:%02d",(int)rise,(int)(rise*60)%60,(int)set,(int)(set*60)%60);
  float side=std::min(230*s,f.innerW*.5f);
  menuAdd(MK_CLOCK,MA_NONE,0,f.innerX,flow.y,f.innerW-side,48*s,m.text[0],m.text[1]).scrolls=true;
  menuAdd(MK_SWITCH,MA_LIVE,0,f.innerX+f.innerW-side,flow.y,side,48*s,"Live Berlin time",nullptr,gWorld.live).scrolls=true; flow.row(62*s);
  flow.put(MK_SLIDER,MA_HOUR,0,f.innerW,58*s,"Time of day",m.text[2]); flow.row(64*s);
  flow.put(MK_SLIDER,MA_DATE,0,f.innerW,58*s,"Month",m.text[1]); flow.row(66*s);
  int columns=f.innerW>540*s?8:4,now=gWorld.live?uiWxNow():m.weather; float h=74*s;
  for(int k=WX_CLEAR;k<WX_COUNT;k++)flow.put(MK_WEATHER,MA_WEATHER,k,flow.cell(columns),h,mnuWeather[k],nullptr,k==now);
  flow.row(h);
}

static void menuOptions(MenuFlow&flow){
  static const struct{int fun;const char*title;} toggles[]={{1,"Vibration"},{0,"Mini map"},{2,"Moon gravity"},{3,"Big head"},{4,"Mate turbo"},{5,"Street party"},{6,"Golden hour"},{7,"Time-lapse"},{8,"Super 8 film"},{9,"Sparklers"}};
  const MenuFrame&f=flow.f; float s=f.s; int columns=f.innerW>480*s?3:f.innerW>300*s?2:1; float w=flow.cell(columns); const uint8_t*fun=(const uint8_t*)&gFun;
  struct Choice{const char*title;MenuAct act;const char*names[3];int count,current;};
  const Choice choices[3]={{"Graphics quality",MA_GRAPHICS,{"Full","Light"},2,gGfxMode==2},{"Frame rate",MA_RATE,{"Smooth","Sharp"},2,!gFun.fast},{"Camera speed",MA_CAMERA,{"Slow","Normal","Fast"},3,gFun.spare==1?0:gFun.spare==2?2:1}};
  int across=columns==3?3:1; float group=flow.cell(across);
  for(int k=0;k<3;k++){ const Choice&c=choices[k]; float x=f.innerX+(k%across)*(group+8*s),part=(group-(c.count-1)*4*s)/c.count;
    menuAdd(MK_LABEL,MA_NONE,0,x,flow.y,group,20*s,c.title).scrolls=true;
    for(int v=0;v<c.count;v++)menuAdd(MK_CHIP,c.act,v,x+v*(part+4*s),flow.y+22*s,part,46*s,c.names[v],nullptr,v==c.current).scrolls=true;
    if(k%across==across-1)flow.row(76*s); }
  flow.put(MK_SWITCH,MA_SOUND,0,w,46*s,"Sound",nullptr,gSound);
  for(auto&t:toggles)flow.put(MK_SWITCH,MA_FUN,t.fun,w,46*s,t.title,nullptr,fun[t.fun]);
  flow.row(46*s);
}

static void menuLines(MenuFlow&flow,const char*const(*lines)[2],int n){
  const MenuFrame&f=flow.f; for(int k=0;k<n;k++){ flow.put(MK_LINE,MA_NONE,0,f.innerW,34*f.s,lines[k][0],lines[k][1]); flow.row(36*f.s); }
}

static void menuSettings(MenuFlow&flow){
  static const char*const pages[3]={"Options","Controls","Credits"};
  static const char*const controls[][2]={{"Move","Drag on the left, or W A S D"},{"Look around","Drag on the right, or mouse"},{"Jump","Round button, or Space"},{"Get on the board","Small button, or F"},{"Ride, enter, sit","Named button, or E"},{"Flick a trick","Swipe in the air, or arrow keys"},{"Photo mode","Memories, or C"},{"Auto explore","Play, or X"},{"This menu","Pause button, Esc, Tab or P"}};
  static const char*const credits[][2]={{"Map data","© OpenStreetMap contributors, ODbL"},{"Textures and sky","Poly Haven and ambientCG, CC0"},{"Lettering","Barlow, SIL Open Font License"},{"Sound and music","Made by the game itself"},{"Fan game","Not affiliated with any brand"}};
  const MenuFrame&f=flow.f; float s=f.s; float tab=std::min(104*s,flow.cell(3)); bool inTitle=f.innerW>480*s;
  for(int k=0;k<3;k++)if(inTitle)menuAdd(MK_CHIP,MA_PAGE,k,f.innerX+f.innerW-(3-k)*(tab+8*s)+8*s,f.y+11*s,tab,44*s,pages[k],nullptr,gMenu.page==k); else flow.put(MK_CHIP,MA_PAGE,k,tab,44*s,pages[k],nullptr,gMenu.page==k);
  if(!inTitle)flow.row(54*s);
  if(gMenu.page==0)menuOptions(flow); else if(gMenu.page==1)menuLines(flow,controls,9); else menuLines(flow,credits,5);
}

static void menuMemories(MenuFlow&flow){
  const MenuFrame&f=flow.f; float s=f.s,w=flow.cell(2); Menu&m=gMenu;
  snprintf(m.text[0],64,"%d of %d",gSpaetiFound,gSpaetiCount); snprintf(m.text[1],64,"%d of %d",gMemFound,gMemCount);
  flow.put(MK_STAT,MA_NONE,(int)(1000.f*gSpaetiFound/std::max(1,gSpaetiCount)),w,108*s,"Spätis found",m.text[0]);
  flow.put(MK_STAT,MA_NONE,(int)(1000.f*gMemFound/std::max(1,gMemCount)),w,108*s,"Moments found",m.text[1]); flow.row(120*s);
  flow.put(MK_BUTTON,MA_ALBUM,0,w,58*s,"Open album",nullptr,true); flow.put(MK_BUTTON,MA_PHOTO,0,w,58*s,"Photo mode"); flow.row(58*s);
}

static MenuFrame menuBuild(){
  Menu&m=gMenu; MenuFrame f=menuFrame(); float s=f.s,h=std::min(58*s,(f.compact?gH-32*s:gH-92*s)/MS_COUNT-4*s); m.n=0;
  for(int k=0;k<MS_COUNT;k++)menuAdd(MK_RAIL,MA_SECTION,k,f.railX+8*s,16*s+(f.compact?8:60)*s+k*(h+4*s),f.railW-16*s,h,mnuSections[k],nullptr,m.section==k);
  MenuFlow flow(f);
  switch(m.section){ case MS_PLAY:menuPlay(flow);break; case MS_YOU:menuYou(flow);break; case MS_WORLD:menuWorld(flow);break; case MS_SETTINGS:menuSettings(flow);break; default:menuMemories(flow); }
  const float over=flow.y+m.scroll-f.bottom; m.scrollMax=over>10*s?over:0; return f;
}

static float menuAlpha(const MenuFrame&f,const MenuItem&i){
  if(!i.scrolls)return 1; float soft=std::min(i.h*.4f,16*f.s); return saturate(1-(f.top-i.y)/soft)*saturate(1-(i.y+i.h-f.bottom-6*f.s)/soft);
}

static void menuGo(int section){ Menu&m=gMenu; if(section==m.section&&menuState()==gState)return; if(m.section==MS_YOU)lookSave(); m.section=section; m.scroll=m.glide=0; m.age=0; m.pressed=m.grab=-1; m.orbit=m.zoom=m.zoomTo=0; memset(m.knob,0,sizeof m.knob); gState=menuState(); }
static void menuReset(){ Menu&m=gMenu; m.base=gState==GS_MENU?GS_MENU:GS_PAUSE; m.section=MS_PLAY; m.focus=m.pressed=m.grab=m.finger=-1; m.keys=false; m.scroll=m.glide=m.age=m.open=0; memset(m.knob,0,sizeof m.knob); }
static void menuLeave(){ if(gMenu.section==MS_YOU)lookSave(); gMenu.section=MS_PLAY; if(gMenu.base==GS_MENU)gameStart(std::max(0,mnArea)); else gState=uiResume; }

static void menuSend(bool now){ Menu&m=gMenu; double t=plNow(); m.unsent=true; if(!now&&t-m.sent<.05)return; int month,day; uiDoy(m.day,month,day); wdSet(std::min(m.hour,23.99f),month,day,m.weather); m.sent=t; m.unsent=false; }
static void menuSlide(const MenuItem&i,float t){ Menu&m=gMenu; t=saturate(t); if(i.act==MA_HOUR)m.hour=t*23.98f; else m.day=std::min(364,(int)(t*365)); menuSend(false); }
static float menuSlider(const MenuItem&i){ return i.act==MA_HOUR?gMenu.hour/24:(gMenu.day+.5f)/365; }

static void menuDo(const MenuItem&i){
  Menu&m=gMenu; plHaptic(HP_SOFT); auPlay(SN_COIN,.12f);
  switch(i.act){
    case MA_SECTION: menuGo(i.arg); break;
    case MA_CONTINUE: auPlay(SN_BELL,.35f); menuLeave(); break;
    case MA_PLACE: auPlay(SN_BELL,.35f); gState=m.base; gameStart(i.arg); break;
    case MA_WEATHER: m.weather=i.arg; menuSend(true); break;
    case MA_LIVE: if(gWorld.live){ m.weather=uiWxNow(); menuSend(true); } else { wdSetLive(); m.unsent=false; } break;
    case MA_SOUND: gSound=!gSound; break;
    case MA_FUN: funSet(i.arg); break;
    case MA_GRAPHICS: gGfxMode=i.arg?2:0; break;
    case MA_RATE: gFun.fast=!i.arg; funSave(); break;
    case MA_CAMERA: gFun.spare=i.arg==0?1:i.arg==2?2:0; funSave(); break;
    case MA_PAGE: m.page=i.arg; m.scroll=m.glide=0; m.age=.12f; break;
    case MA_LOOKTAB: m.lookTab=i.arg; m.zoomTo=i.arg==1?.75f:0; m.scroll=m.glide=0; m.age=.12f; break;
    case MA_LOOK: gLook.v[i.arg]=(uint8_t)i.value; lookSave(); break;
    case MA_RANDOM: m.seed=hash2((int)m.seed,(int)(plNow()*1000)); gLook=lookRandom(m.seed); lookSave(); break;
    case MA_DONE: menuGo(MS_PLAY); break;
    case MA_ALBUM: gState=GS_ALBUM; break;
    case MA_PHOTO: gState=GS_PLAY; meCamera(true); break;
    default: break;
  }
}

static int menuNeighbour(int from,v2 dir){
  const Menu&m=gMenu; int best=-1; float bestCost=1e9f; const MenuItem&a=m.item[from]; v2 c{a.x+a.w*.5f,a.y+a.h*.5f};
  for(int k=0;k<m.n;k++){ const MenuItem&b=m.item[k]; if(k==from||!menuActs(b))continue;
    v2 q{clampf(c.x,b.x+b.w*.2f,b.x+b.w*.8f),b.y+b.h*.5f}; if(dir.x!=0)q.x=b.x+b.w*.5f; v2 d=q-c; float along=dot(d,dir),across=fabsf(cross(d,dir)); if(along<4)continue;
    float cost=along+across*3; if(cost<bestCost){bestCost=cost;best=k;} }
  return best<0?from:best;
}

void uiKey(int key){
  Menu&m=gMenu; if(!menuShown(gState)||m.n==0)return; bool first=!m.keys; m.keys=true;
  if(m.focus<0||m.focus>=m.n||!menuActs(m.item[m.focus])){
    m.focus=m.section; first=key!=UK_OK;
    if(key==UK_OK&&m.section==MS_PLAY)for(int k=MS_COUNT;k<m.n;k++)if(menuActs(m.item[k])){ m.focus=k; break; }
  }
  if(key==UK_OK){ MenuItem i=m.item[m.focus]; menuDo(i); return; }
  if(first)return;
  const MenuItem&i=m.item[m.focus];
  if(i.kind==MK_SLIDER&&key<=UK_RIGHT){ menuSlide(i,menuSlider(i)+(key==UK_RIGHT?1.f:-1.f)*(i.act==MA_HOUR?1/48.f:1/24.f)); plHaptic(HP_TICK); return; }
  const v2 dir[4]={{-1,0},{1,0},{0,-1},{0,1}}; m.focus=menuNeighbour(m.focus,dir[key]); plHaptic(HP_TICK);
  const MenuItem&to=m.item[m.focus]; MenuFrame f=menuFrame(); if(to.scrolls)m.scroll=clampf(m.scroll+std::max(0.f,to.y+to.h-f.bottom)-std::max(0.f,f.top-to.y),0,m.scrollMax);
}

static void menuTouch(const MenuFrame&f,int id,Touch&t){
  Menu&m=gMenu; float s=f.s; v2 at{t.x,t.y},from{t.x0,t.y0};
  if(t.began&&m.finger<0){
    m.finger=id; m.glide=0; m.keys=false; m.dragging=false; m.pressed=m.grab=-1; uiLast[id]=from;
    for(int k=0;k<m.n;k++){ const MenuItem&i=m.item[k]; if(menuActs(i)&&menuAlpha(f,i)>.4f&&uiIn({i.x,i.y,i.w,i.h},from.x,from.y)){ m.pressed=m.focus=k; if(i.kind==MK_SLIDER)m.grab=k; } }
  }
  if(m.finger!=id)return;
  v2 step=at-uiLast[id]; uiLast[id]=at; bool inPanel=uiIn({f.x,f.y,f.w,f.h},from.x,from.y);
  if(m.grab>=0){ const MenuItem&i=m.item[m.grab]; menuSlide(i,(at.x-i.x-14*s)/(i.w-28*s)); }
  else { if(len(at-from)>10*s)m.dragging=true;
    if(m.dragging&&inPanel){ m.scroll=clampf(m.scroll-step.y,0,m.scrollMax); m.pressed=-1; m.glide=lerp(m.glide,-step.y/std::max(m.dt,.004f)*.12f,.5f); }
    if(m.dragging&&!inPanel&&m.section==MS_YOU)m.orbit+=step.x/(140*s); }
  if(t.ended||!t.down){ int hit=m.pressed; m.finger=-1; m.grab=-1; m.pressed=-1; if(m.unsent)menuSend(true); if(hit>=0&&m.item[hit].kind!=MK_SLIDER){ uiPress.v=-3; MenuItem i=m.item[hit]; if(uiIn({i.x-12*s,i.y-12*s,i.w+24*s,i.h+24*s},at.x,at.y))menuDo(i); } }
}

static void menuWheel(const MenuFrame&f){
  Menu&m=gMenu;
  if(gWheel.dy!=0){
    if(m.section==MS_YOU&&gWheel.at.x<f.x)m.zoomTo=saturate(m.zoomTo+gWheel.dy/(400*f.s)); else m.glide-=gWheel.dy;
    m.keys=false;
  }
  if(m.finger>=0||m.glide==0)return;
  const float part=fabsf(m.glide)<.5f?m.glide:m.glide*(1-expf(-m.dt*18));
  const float to=m.scroll+part; m.scroll=clampf(to,0,m.scrollMax); m.glide=m.scroll==to?m.glide-part:0;
}

static void menuPinch(){
  Menu&m=gMenu; v2 p[2]; int n=0; for(auto&t:gTouch)if(t.down&&n<2)p[n++]={t.x,t.y};
  float d=n==2?len(p[0]-p[1]):0; if(d>0&&m.pinch>0)m.zoomTo=saturate(m.zoomTo+(d-m.pinch)/(160*uiS())); m.pinch=d;
}

static void menuInput(){
  Menu&m=gMenu; m.dt=uiDt; m.open=gShotMode?1:std::min(1.f,m.open+uiDt/.22f); m.age=gShotMode?1:std::min(1.f,m.age+uiDt/.2f);
  if(gState==GS_MENU)m.base=GS_MENU;
  if(gState!=menuState())gState=menuState();
  if(m.grab<0&&!m.unsent&&(gWorld.live||wdGlide>=1)){ m.hour=gWorld.hour; m.day=uiDoyOf(gWorld.month,gWorld.day); m.weather=gWorld.wx; }
  if(m.unsent)menuSend(false);
  menuWheel(menuFrame());
  MenuFrame f=menuBuild(); m.scroll=clampf(m.scroll,0,m.scrollMax); if(m.section==MS_YOU)menuPinch();
#ifdef SPATI_MACAPP
  const int code[6]={123,124,126,125,36,49}; for(int k=0;k<6;k++)if(macHit[code[k]]){ macHit[code[k]]=false; uiKey(std::min(k,(int)UK_OK)); }
#endif
  for(int k=0;k<10&&menuShown(gState);k++)menuTouch(f,k,gTouch[k]);
  uiPress.to(m.pressed>=0?1:0,520,24);
  if(gState==GS_LOOK){ m.zoom+=(m.zoomTo-m.zoom)*saturate(uiDt*7); lookCam(uiDt,m.orbit,m.zoom); }
}

static void menuIcon(int section,v2 c,float r,uint32_t k){
  float w=r*.17f; auto line=[&](float a,float b,float d,float e){uiLine(c.x+a*r,c.y+b*r,c.x+d*r,c.y+e*r,w,k);};
  switch(section){
    case MS_PLAY:{ v2 p[3]={{c.x-r*.5f,c.y-r*.72f},{c.x+r*.72f,c.y},{c.x-r*.5f,c.y+r*.72f}}; uiStroke(p,3,w,k,true); break; }
    case MS_YOU: uiRing(c.x,c.y-r*.38f,r*.38f,w,k); uiArc(c.x,c.y+r*.86f,r*.72f,PI*1.06f,PI*1.94f,w,k); break;
    case MS_WORLD: uiRing(c.x,c.y,r*.36f,w,k); for(int i=0;i<8;i++){float a=i*PI/4;line(cosf(a)*.64f,sinf(a)*.64f,cosf(a)*.88f,sinf(a)*.88f);} break;
    case MS_SETTINGS: for(int i=-1;i<=1;i++){float x=i==0?.35f:-.3f;line(-.8f,i*.55f,x-.2f,i*.55f);line(x+.2f,i*.55f,.8f,i*.55f);uiRing(c.x+x*r,c.y+i*.55f*r,r*.17f,w,k);} break;
    default:{ v2 p[4]={{c.x-r*.8f,c.y-r*.62f},{c.x+r*.8f,c.y-r*.62f},{c.x+r*.8f,c.y+r*.66f},{c.x-r*.8f,c.y+r*.66f}}; uiStroke(p,4,w,k,true); v2 q[5]={{c.x-r*.72f,c.y+r*.5f},{c.x-r*.25f,c.y-r*.05f},{c.x+r*.08f,c.y+r*.3f},{c.x+r*.34f,c.y+r*.02f},{c.x+r*.72f,c.y+r*.42f}}; uiStroke(q,5,w,k); uiDisc(c.x+r*.36f,c.y-r*.26f,r*.13f,k); }
  }
}

static void menuShade(int from,float y0,float y1,uint32_t top,uint32_t bottom){ for(int k=from;k<uiN;k++){ uint32_t a=uiBuf[k].rgba; uiBuf[k].rgba=(uiMix(top,bottom,saturate((uiBuf[k].y-y0)/(y1-y0)))&0xffffff)|(a&0xff000000); } }

static void menuPlaceArt(int area,float x,float y,float w,float h){
  static const uint32_t sky[PL_COUNT][2]={{rgb(58,92,132),rgb(214,160,122)},{rgb(46,78,128),rgb(120,160,190)},{rgb(38,66,84),rgb(196,132,84)},{rgb(70,72,112),rgb(222,140,104)},{rgb(40,84,104),rgb(108,160,158)},{rgb(56,56,72),rgb(116,104,120)},{rgb(60,112,158),rgb(236,182,120)},{rgb(42,86,96),rgb(210,170,96)},{rgb(74,74,124),rgb(238,164,110)}};
  int from=uiN; uiPanel(x,y,w,h,14*uiS(),rgb(255,255,255)); menuShade(from,y,y+h,sky[area][0],sky[area][1]);
  float u=std::min((h-28*uiS())/1.12f,w*.32f),b=y+h,cx=x+w-u*1.05f; uint32_t k=rgb(22,26,34);
  auto box=[&](float a,float c,float d,float e){uiRect(cx+a*u,b-e*u,d*u,(e-c)*u,k);};
  auto line=[&](float a,float c,float d,float e,float t){uiLine(cx+a*u,b-c*u,cx+d*u,b-e*u,t*u,k);};
  auto dome=[&](float a,float c,float r){for(int i=0;i<16;i++){float t=PI+i*PI/16,q=t+PI/16;uiTri({cx+a*u,b-c*u},{cx+a*u+cosf(t)*r*u,b-c*u+sinf(t)*r*u*1.15f},{cx+a*u+cosf(q)*r*u,b-c*u+sinf(q)*r*u*1.15f},k);}};
  switch(area){
    case PL_ISLAND: box(-.62f,0,1.24f,.34f); box(-.24f,.34f,.48f,.16f+.34f); dome(0,.5f,.25f); line(0,.75f,0,1,.025f); dome(-.5f,.34f,.1f); dome(.5f,.34f,.1f); break;
    case PL_ALEX: line(0,0,0,.62f,.05f); uiDisc(cx,b-.68f*u,.09f*u,k); line(0,.74f,0,1.12f,.02f); box(-.6f,0,.3f,.3f); box(.2f,0,.4f,.4f); break;
    case PL_KOTTI: box(-.8f,.34f,1.6f,.06f+.34f); for(int i=-2;i<=2;i++)line(i*.32f,0,i*.32f,.36f,.035f); box(-.6f,.44f,1.0f,.66f); break;
    case PL_SCHOENHAUSER: for(int i=0;i<4;i++)box(-.7f+i*.36f,0,.34f,.55f+.08f*((i*5)%3)); break;
    case PL_INSEL: line(-.75f,.16f,.75f,.16f,.07f); for(int i=-1;i<=1;i++)uiArc(cx+i*.44f*u,b,.2f*u,PI,2*PI,.05f*u,k); box(.2f,.2f,.2f,.8f); box(.45f,.2f,.2f,.66f); break;
    case PL_TOUR: uiRing(cx,b-.5f*u,.34f*u,.05f*u,k); uiTri({cx+.2f*u,b-.7f*u},{cx-.12f*u,b-.55f*u},{cx+.05f*u,b-.38f*u},k); uiTri({cx-.2f*u,b-.3f*u},{cx-.12f*u,b-.55f*u},{cx+.05f*u,b-.38f*u},k); break;
    case PL_TEMPELHOF:{ box(-.85f,0,1.7f,.07f); line(-.28f,.06f,-.2f,.26f,.05f); v2 c{cx+.28f*u,b-.78f*u}; uiTri({c.x,c.y-.2f*u},{c.x+.15f*u,c.y},{c.x,c.y+.2f*u},mnuAccent); uiTri({c.x,c.y-.2f*u},{c.x-.13f*u,c.y},{c.x,c.y+.2f*u},rgb(222,84,62)); uiLine(c.x,c.y+.2f*u,cx-.2f*u,b-.24f*u,.012f*u,k); uiDisc(cx-.2f*u,b-.3f*u,.04f*u,k); break; }
    case PL_SIEGESSAEULE: box(-.24f,0,.48f,.1f); box(-.17f,.1f,.34f,.24f); line(0,.2f,0,.78f,.11f); box(-.09f,.78f,.18f,.82f); line(0,.8f,0,1.02f,.035f); line(0,.95f,.13f,1.05f,.04f); line(0,.95f,-.11f,1.08f,.04f); break;
    default: for(int i=0;i<6;i++)box(-.5f+i*.187f,0,.065f,.46f); box(-.54f,.46f,1.08f,.62f); box(-.3f,.62f,.6f,.7f); for(int i=-1;i<=1;i++)line(i*.09f,.7f,i*.09f+.03f,.84f,.045f); line(0,.8f,0,.98f,.02f); break;
  }
}

static void menuFocusRing(const MenuItem&i,float r){
  float s=uiS(),x=i.x-3*s,y=i.y-3*s,X=i.x+i.w+3*s,Y=i.y+i.h+3*s; r=std::min(r+3*s,(Y-y)*.5f); v2 p[28]; int n=0; const v2 c[4]={{X-r,y+r},{X-r,Y-r},{x+r,Y-r},{x+r,y+r}};
  for(int k=0;k<4;k++)for(int j=0;j<7;j++){float a=(k-1+j/6.f)*PI*.5f;p[n++]=c[k]+v2{cosf(a),sinf(a)}*r;} uiStroke(p,n,2.6f*s,mnuText,true);
}
static void menuTextMid(float x,float cy,float px,uint32_t c,const char*t,int align,float room,bool bold=false){ float o=uiWt; if(bold)uiWt=1.28f; uiFit(x,cy-px*.5f,px,c,t,align,room); uiWt=o; }

static void menuSliderDraw(const MenuItem&i){
  float s=uiS(),x0=i.x+14*s,x1=i.x+i.w-14*s,y=i.y+38*s,t=menuSlider(i),x=lerp(x0,x1,t),r=5*s; bool hour=i.act==MA_HOUR;
  menuTextMid(i.x,i.y+9*s,15*s,mnuText,i.title,0,i.w*.4f,true); menuTextMid(i.x+i.w,i.y+9*s,14*s,mnuDim,i.note,2,i.w*.58f);
  static const uint32_t year[5]={rgb(168,196,222),rgb(132,196,104),rgb(104,176,78),rgb(222,142,62),rgb(168,196,222)};
  for(int k=0;k<48;k++){ auto colour=[&](float q){return hour?uiSkyC(uiEl(gMenu.day,q*24)):uiMix(year[(int)(q*3.999f)],year[(int)(q*3.999f)+1],q*3.999f-floorf(q*3.999f));};
    float a=k/48.f,b=(k+1)/48.f; uint32_t c0=colour(a),c1=colour(b); uiQuad4({lerp(x0,x1,a),y-r,0,0,c0},{lerp(x0,x1,b),y-r,0,0,c1},{lerp(x0,x1,b),y+r,0,0,c1},{lerp(x0,x1,a),y+r,0,0,c0}); }
  uiDisc(x0,y,r,hour?uiSkyC(uiEl(gMenu.day,0)):year[0]); uiDisc(x1,y,r,hour?uiSkyC(uiEl(gMenu.day,24)):year[4]);
  uiShadow(x-12*s,y-12*s,24*s,24*s,12*s,8*s,.4f); uiDisc(x,y,(12+2*(gMenu.grab>=0&&&gMenu.item[gMenu.grab]==&i))*s,mnuText); uiDisc(x,y,5*s,rgb(44,48,60));
}

static void menuItemDraw(const MenuItem&i,int index){
  Menu&m=gMenu; float s=uiS(),cx=i.x+i.w*.5f,cy=i.y+i.h*.5f,r=14*s; bool hot=m.pressed==index; float&knob=m.knob[index]; knob=m.age<.05f||gShotMode?(float)i.on:knob+((float)i.on-knob)*saturate(m.dt*16);
  uint32_t fill=hot?rgba8(255,255,255,52):mnuFill;
  switch(i.kind){
    case MK_RAIL:{ uint32_t c=i.on?mnuOnAccent:mnuText; if(knob>.01f)uiPanel(i.x,i.y,i.w,i.h,r,uiA(mnuAccent,knob)); else if(hot)uiPanel(i.x,i.y,i.w,i.h,r,fill);
      if(i.w<100*s){ menuIcon(i.arg,{cx,i.y+i.h*.33f},10*s,c); menuTextMid(cx,i.y+i.h*.76f,14*s,c,i.title,1,i.w-4*s,i.on); } else { menuIcon(i.arg,{i.x+26*s,cy},11*s,c); menuTextMid(i.x+50*s,cy,17*s,c,i.title,0,i.w-56*s,i.on); } break; }
    case MK_PRIMARY: uiShadow(i.x,i.y+4*s,i.w,i.h,r,14*s,.35f); uiPanel(i.x,i.y,i.w,i.h,r,mnuAccent); uiDisc(i.x+32*s,cy,17*s,mnuOnAccent); uiTri({i.x+27*s,cy-8*s},{i.x+41*s,cy},{i.x+27*s,cy+8*s},mnuAccent); menuTextMid(i.x+62*s,cy,22*s,mnuOnAccent,i.title,0,i.w*.4f,true); menuTextMid(i.x+i.w-20*s,cy,16*s,mnuOnAccent,i.note,2,i.w*.45f); break;
    case MK_PLACE: menuPlaceArt(i.arg,i.x,i.y,i.w,i.h); { int from=uiN; uiPanel(i.x,i.y,i.w,i.h,r,rgba8(10,12,18,150)); for(int k=from;k<uiN;k++)uiBuf[k].rgba=uiA(uiBuf[k].rgba,1-.85f*saturate((uiBuf[k].x-i.x)/i.w)); }
      menuTextMid(i.x+14*s,i.y+17*s,15.5f*s,mnuText,i.title,0,i.w-(i.on?40:24)*s,true); if(i.on){ uiDisc(i.x+i.w-14*s,i.y+14*s,6*s,mnuOnAccent); uiDisc(i.x+i.w-14*s,i.y+14*s,4*s,mnuAccent); } break;
    case MK_SWITCH:{ uiPanel(i.x,i.y,i.w,i.h,r,fill); menuTextMid(i.x+14*s,cy,16*s,mnuText,i.title,0,i.w-76*s); float x=i.x+i.w-54*s; uiPanel(x,cy-12*s,42*s,24*s,12*s,uiMix(rgb(74,78,90),mnuAccent,knob)); uiDisc(x+(12+18*knob)*s,cy,9*s,uiMix(rgb(214,216,222),mnuOnAccent,knob)); break; }
    case MK_CHIP: uiPanel(i.x,i.y,i.w,i.h,r,fill); if(knob>.01f)uiPanel(i.x,i.y,i.w,i.h,r,uiA(mnuText,knob)); menuTextMid(cx,cy,15*s,knob>.5f?rgb(24,26,34):mnuText,i.title,1,i.w-10*s,i.on); break;
    case MK_SLIDER: menuSliderDraw(i); break;
    case MK_WEATHER: uiPanel(i.x,i.y,i.w,i.h,r,i.on?rgba8(255,255,255,70):fill); if(i.on)uiPanel(cx-12*s,i.y+i.h-6*s,24*s,3*s,1.5f*s,mnuAccent); uiWxIcon(i.arg,cx,i.y+27*s,15*s,mnuText,false); menuTextMid(cx,i.y+56*s,14*s,mnuText,i.title,1,i.w-6*s); break;
    case MK_SWATCH:{ if(knob>.01f)uiRing(cx,cy,18*s,2.6f*s,uiA(mnuText,knob)); uiDisc(cx,cy,(16-2.5f*knob)*s,rgba8(255,255,255,90)); uiDisc(cx,cy,(15-2.5f*knob)*s,lookColour(i.arg,i.value)); break; }
    case MK_BUTTON: uiPanel(i.x,i.y,i.w,i.h,r,i.on?mnuAccent:hot?fill:rgba8(255,255,255,40)); menuTextMid(cx,cy,17*s,i.on?mnuOnAccent:mnuText,i.title,1,i.w-16*s,true); break;
    case MK_LABEL: menuTextMid(i.x,cy,14*s,mnuDim,i.title,0,i.w); break;
    case MK_CLOCK:{ float px=42*s,w=uiTextW(px,i.title)+14*s; menuTextMid(i.x,cy,px,mnuText,i.title,0,i.w); if(i.w-w>70*s)menuTextMid(i.x+w,cy+6*s,16*s,mnuDim,i.note,0,i.w-w-8*s); break; }
    case MK_STAT: uiPanel(i.x,i.y,i.w,i.h,r,mnuFill); menuTextMid(i.x+16*s,i.y+22*s,15*s,mnuDim,i.title,0,i.w-32*s); menuTextMid(i.x+16*s,i.y+54*s,30*s,mnuText,i.note,0,i.w-32*s,true); uiPanel(i.x+16*s,i.y+i.h-22*s,i.w-32*s,6*s,3*s,rgba8(255,255,255,44)); if(i.arg>0)uiPanel(i.x+16*s,i.y+i.h-22*s,std::max(6*s,(i.w-32*s)*i.arg*.001f),6*s,3*s,mnuAccent); break;
    case MK_LINE: menuTextMid(i.x,cy,16*s,mnuText,i.title,0,i.w*.36f,true); menuTextMid(i.x+i.w*.38f,cy,15*s,mnuDim,i.note,0,i.w*.62f); uiRect(i.x,i.y+i.h,i.w,std::max(1.f,.6f*s),rgba8(255,255,255,28)); break;
  }
  if(m.keys&&m.focus==index)menuFocusRing(i,i.kind==MK_SWATCH?20*s:r);
}

static void menuDraw(){
  Menu&m=gMenu; MenuFrame f=menuBuild(); float s=f.s,ease=1-powf(1-m.open,3),slide=1-powf(1-m.age,3); bool scene=m.section==MS_YOU||m.section==MS_WORLD;
  gRdBlur=scene?0:.92f*ease; uiRect(0,0,gW,gH,rgba8(10,12,18,(int)((scene?20:96)*ease)));
  auto flushAs=[&](int from,float alpha,v2 shift){ uiFade(from,alpha); if(shift.x!=0||shift.y!=0)uiXf(from,{0,0},0,1,shift); };
  int from=uiN; v2 rise{0,(1-ease)*18*s};
  uiShadow(f.railX,16*s,f.railW,gH-32*s,22*s,22*s,.35f); uiPanel(f.railX,16*s,f.railW,gH-32*s,22*s,mnuGlass); uiShadow(f.x,f.y,f.w,f.h,22*s,22*s,.35f); uiPanel(f.x,f.y,f.w,f.h,22*s,mnuGlass);
  if(!f.compact)menuTextMid(f.railX+20*s,46*s,20*s,mnuText,"Spätisurfintin",0,f.railW-32*s,true);
  if(m.section!=MS_YOU)menuTextMid(f.innerX,f.y+34*s,28*s,mnuText,mnuSections[m.section],0,f.innerW,true);
  if(m.scrollMax>1){ float room=f.bottom-f.top,bar=room*room/(room+m.scrollMax); uiPanel(f.x+f.w-9*s,f.top+(room-bar)*m.scroll/m.scrollMax,4*s,bar,2*s,rgba8(255,255,255,90)); }
  flushAs(from,ease,rise);
  for(int k=0;k<m.n;k++){ const MenuItem&i=m.item[k]; float a=menuAlpha(f,i); if(a<.01f)continue; if(uiN>12000)uiFlush(); int at=uiN; menuItemDraw(i,k);
    if(m.pressed==k)uiXf(at,{i.x+i.w*.5f,i.y+i.h*.5f},0,1-.035f*uiPress.x); flushAs(at,ease*a*(i.kind==MK_RAIL?1:slide),rise+v2{i.kind==MK_RAIL?0:(1-slide)*16*s,0}); }
}

static float uiCameraSpeed(){ return gFun.spare==1?.6f:gFun.spare==2?1.5f:1.f; }

static bool uiLive(int state){ return state==GS_PLAY||state==GS_SHOP; }
void uiBack(){
  if(gCamMode)meCamera(false);
  else if(uiLive(gState)){ uiResume=gState; gState=GS_PAUSE; auPlay(SN_COIN,.25f); }
  else if(gState==GS_ALBUM)gState=menuState();
  else if(gState==GS_LOOK)menuGo(MS_PLAY);
  else if(menuShown(gState))menuLeave();
}
void uiInput(){ float s=uiS(); double now=plNow(); uiDt=clampf((float)(now-uiT0),.001f,.1f); uiT0=now; gIn=Input{};
#ifdef SPATI_MACAPP
  for(int code:{53,48,35})if(macHit[code]){ macHit[code]=false; gBackPressed=true; }
#endif
  if(gBackPressed){ gBackPressed=false; uiBack(); }
  if(uiLive(gState))uiResume=gState; if(gState==GS_LOAD||gState==GS_MENU)uiResume=GS_PLAY;
  if(gState!=uiPrevState){
    if(!(uiLive(gState)&&uiLive(uiPrevState))){ uiStick=-1; for(int i=0;i<10;i++)if(uiRole[i])uiRole[i]=UR_DEAD; }
    if(menuShown(gState)&&!menuShown(uiPrevState)&&uiPrevState!=GS_ALBUM)menuReset();
    uiPrevState=gState; uiLookQ={0,0}; uiTouchT=now; }
  if(!uiLive(gState)){
    if(menuShown(gState))menuInput();
    else if(gState==GS_ALBUM)for(auto&t:gTouch)if(t.ended&&len(v2{t.x,t.y}-uiPauseC())<38*s&&len(v2{t.x0,t.y0}-uiPauseC())<38*s)gState=menuState();
    for(int i=0;i<10;i++)if(!gTouch[i].down)uiRole[i]=UR_NONE;
    return; }
  { bool cam=gCamMode&&gState==GS_PLAY,shop=gState==GS_SHOP,ride=!shop&&(trRiding()||gPl.mode==MD_RIDE_U8); int vc=cam?0:uiVc(); bool foot=!cam&&!shop&&!vc&&!ride,sk=foot&&gPl.mode==MD_SKATE,air=sk&&gPl.p.y>mapGround(gPl.p.x,gPl.p.z,gPl.p.y)+.12f; float gas=0,brk=0,R=uiR(); bool act=false; v2 P=uiPauseC();
  if(vc!=uiVcP){uiVcP=vc;uiSlide={0,0};uiLev=0;uiRotT=0;if(vc)plHaptic(HP_SOFT);} uiTok=uiTokPos(uiTokOn); UiAction action=uiAction(); bool sport=spActive()!=SP_NONE; if(sport)foot=sk=false; int nd=0; float dn2=0; for(auto&t:gTouch)if(t.down){nd++;dn2=nd==1?t.y-t.y0:std::min(dn2,t.y-t.y0);} if(nd||gShotMode)uiTouchT=now;
  auto use=[&](v2 p){gIn.use=true;plHaptic(HP_POP);uiBurst(p,1,{0,0});}; if(nd==2&&dn2>70*s&&(vc||ride)&&gPrompt[0]&&now-uiUseT>1){uiUseT=now;use({gW*.5f,gH*.5f});}
  bool steer=false; uiJmpOn=false; uiJmpC=0; { static float ft=0; bool up=vc&&vc<4&&!gFeel.ground&&vc==uiVcP; ft=up?ft+uiDt:0; uiVFly=ft>.1f; } uiAirUi=air||uiVFly; uiMapOn=false; uiHbP=uiGasP=uiBrkP=false;
  for(int i=0;i<10;i++){ Touch&t=gTouch[i]; v2 q{t.x,t.y};
    if(t.began){ v2 o{t.x0,t.y0}; uiLast[i]=o; uiFired[i]=false; uiAcc[i]={0,0}; uiT[i]=now; uiStill[i]=true; uiLk[i]=false; uiCrT[i]=0; int r=UR_LOOK;
      if(cam)r=len(o-P)<36*s?UR_CAM:len(o-uiShutC())<52*s?UR_SHUT:UR_LOOK;
      else if(len(o-P)<34*s)r=UR_PAUSE;
      else if(gFun.map&&!shop&&!ride&&len(o-uiMiniC())<46*s)r=UR_MAP;
      else if(action.on&&uiIn(action.box,o.x,o.y)){r=UR_USE;plHaptic(HP_TICK);}
      else if(vc==1&&len(o-uiRadC2())<36*s){r=UR_RADIO;uiRadA=0;plHaptic(HP_TICK);}
      else if(vc==1&&len(o-uiHbC())<44*s){r=UR_HB;plHaptic(HP_HEAVY);}
      else if((foot||sport||(vc&&vc!=4))&&len(o-uiJmpP())<58*s){ r=UR_ACT; uiJmpT0=now; uiJmpN=0; uiAirF={0,0}; plHaptic(HP_SOFT); if(sk&&!air)gIn.actDown=true; }
      else if(foot&&len(o-uiStepC())<37*s){ r=UR_BOARD; plHaptic(HP_TICK); uiStepS.v=-9; }
      else if(vc>=4&&o.x>R-(vc==4?150:272)*s&&o.x<R-(vc==4?0:152)*s&&o.y>gH-230*s){r=UR_LEVER;plHaptic(HP_SOFT);}
      else if(vc&&vc<4&&o.x>R-(vc==1?338:388)*s&&o.x<R-144*s&&o.y>gH-172*s){ r=UR_PEDAL; plHaptic(HP_SOFT); if(o.x>R-(vc==1?242:298)*s)uiTapGas=now; }
      else if(vc&&vc!=4&&o.x<gW*.45f){ r=UR_WHEEL; if(len(o-uiHubC(vc))<40*s)plHaptic(HP_TICK); }
      else if(!vc&&!ride&&o.x<gW*.45f&&uiStick<0){r=UR_STICK;uiStick=i;uiStickO=uiStickP=o;}
      uiRole[i]=r; }
    int r=uiRole[i]; if(!r)continue; bool end=t.ended||!t.down; v2 d=q-uiLast[i]; float mv=len(q-v2{t.x0,t.y0}); if(mv>14*s)uiStill[i]=false; bool tap=end&&uiStill[i]&&now-uiT[i]<.45;
    if(tap&&(r==UR_LOOK||r==UR_STICK)&&!cam){ bool dbl=t.x>gW*.45f&&now-uiTapT<.38; if(uiTokOn&&(dbl||len(q-uiTok)<90*s)&&now-uiUseT>.4){uiUseT=now;use(uiTok);uiCrT[i]=0;} if(t.x>gW*.45f)uiTapT=now; }
    if(r==UR_STICK){ uiStickP=q; float K=58*s; v2 e=q-uiStickO; float l=len(e); if(l>K*1.6f){uiStickO+=e*((l-K*1.6f)/l);e=q-uiStickO;l=len(e);} float m=saturate((l/K-.06f)/.86f); if(l>0&&!end)gIn.move={e.x/l*m,-e.y/l*m}; }
    else if(r==UR_WHEEL){ v2 H=uiHubC(vc),a=uiLast[i]-H; float l=std::max(len(a),40*s); uiRotT=clampf(uiRotT+(vc==1||vc==5?(l<150*s?cross(a,d)/(l*l)*1.15f:d.x/(100*s)):d.x/(95*s)),-1.55f,1.55f); steer=!end; if(tap&&len(q-H)<48*s){ uiHornT=now; uiBellS.v=26; plHaptic(HP_POP); auPlay(vc==1?SN_HORN:SN_BELL); uiBurst(H,0,{0,0}); } }
    else if(r==UR_PEDAL&&!end&&vc!=4&&len(q-uiJmpP())<46*s){ uiRole[i]=UR_ACT; uiJmpT0=now; uiJmpN=0; uiAirF={0,0}; plHaptic(HP_SOFT); }
    else if(r==UR_PEDAL&&!end){ if(vc==1){ bool g=q.x>R-242*s; float v=clampf(.6f+(gH-60*s-q.y)/(110*s),.5f,1); if(g){gas=std::max(gas,v);uiGasP=true;}else{brk=std::max(brk,v);uiBrkP=true;} } else if(q.x>R-298*s){ float sp=len(d)/std::max(uiDt,.004f)/s; gas=std::max(gas,(now-uiTapGas<.45||sp>120)?1.f:.78f); uiGasP=true; } else {brk=1;uiBrkP=true;} }
    else if(r==UR_LEVER){ float o0=uiLev; uiLev=clampf(uiLev-d.y/(70*s),-1,1); if((int)floorf(o0*5)!=(int)floorf(uiLev*5))plHaptic(HP_TICK); if(end&&fabsf(uiLev)<.16f)uiLev=0; }
    else if(r==UR_HB&&!end){ uiHbP=true; act=true; }
    else if(r==UR_RADIO){ uiRadA+=(d.x-d.y)/(26*s); int st=(int)uiRadA; if(tap)st=1; if(st){uiRadA-=tap?0:st;gRadio=((gRadio+st)%(RADIO_COUNT+1)+RADIO_COUNT+1)%(RADIO_COUNT+1);plHaptic(HP_TICK);uiRadS.v+=st*9;} if(!end||st)uiRadT=now; }
    else if(r==UR_USE){ if(end&&uiIn(action.box,q.x,q.y)&&now-uiUseT>.4){uiUseT=now;use({action.box.x+action.box.w*.5f,action.box.y+27*s});} }
    else if(r==UR_BOARD){ if(end&&len(q-uiStepC())<56*s&&foot){ gIn.board=true; uiStepS.v=14; uiBdF.v=26; plHaptic(HP_HEAVY); auPlay(SN_LAND,.4f); } }
    else if(r==UR_ACT){ bool fly=air||(foot&&!sk&&gPl.p.y>mapGround(gPl.p.x,gPl.p.z,gPl.p.y)+.15f)||uiVFly; uiAirF=uiAirF*expf(-uiDt*9)+d;
      if(fly&&!uiCrT[i]&&uiJmpC<=0){ uiJmpT0=now; if(!uiFired[i]&&len(uiAirF)>24*s){v2 f=norm(uiAirF);gIn.flick={f.x,-f.y};uiFired[i]=true;uiAirT=now;uiLast2=f;plHaptic(HP_POP);uiBurst(q,2,f);} }
      else { if(!uiCrT[i]){uiCrT[i]=now;uiJmpT0=now;if(sk)gIn.actDown=true;} float c=saturate((float)(now-uiJmpT0)/.55f); uiJmpOn=true; uiJmpC=std::max(.02f,c); int n=(int)(c*c*3+c*5); if(n!=uiJmpN){uiJmpN=n;plHaptic(HP_TICK);auPlay(SN_COIN,.03f+.02f*c);}
        if(vc){gIn.hopCharge=std::max(.01f,c);} else if(sk)act=true;
        if(end){ if(vc){gIn.hopCharge=0;gIn.hop=std::max(.25f,c);} else if(sk){act=false;gIn.actUp=true;} else {gIn.actDown=true;act=true;uiPopT=now+.05;} uiCrT[i]=0; uiPopJ(); } } }
    else if(r==UR_MAP&&!end)uiMapOn=true;
    else if(r==UR_LOOK){ float k=.85f*PI/(gW*.5f)*(cam?.6f:1.f)*uiCameraSpeed(); bool fly=air||uiVFly; uiAcc[i]=uiAcc[i]*expf(-uiDt*9)+d; v2 a=uiAcc[i];
      if(fly&&!cam){ if(!uiFired[i]&&len(a)>24*s){ v2 f=norm(a); gIn.flick={f.x,-f.y}; uiFired[i]=true; uiAirT=now; uiLast2=f; plHaptic(HP_POP); uiBurst(q,2,f); } }
      else { uiFired[i]=false; uiAcc[i]*=.6f; if(uiLk[i])uiLookQ+=v2{d.x*k,-d.y*k}; else if(mv>6*s)uiLk[i]=true; } }
    uiLast[i]=q; if(end){ if(r==UR_STICK&&uiStick==i)uiStick=-1; if(r==UR_PAUSE&&len(q-P)<60*s)gState=GS_PAUSE; if(r==UR_CAM)meCamera(!cam); if(r==UR_SHUT){meShoot();plHaptic(HP_POP);} uiRole[i]=0; } }
  if(uiPopT>0){ if(now>=uiPopT){gIn.actUp=true;uiPopT=0;}else act=true; } gIn.act=act;
  if(!steer)uiRotT*=expf(-uiDt*9); uiCrit(uiRotS,uiRotT,38,uiDt); if(!vc){ uiCrit(uiMvX,gIn.move.x,50,uiDt); uiCrit(uiMvY,gIn.move.y,50,uiDt); gIn.move={uiMvX.x,uiMvY.x}; float l=len(gIn.move); if(l<.012f)gIn.move={0,0}; else if(l>1)gIn.move=gIn.move/l; } else {uiMvX={};uiMvY={};} if(vc&&vc!=4){ float x=clampf(uiRotT/1.35f,-1,1),m=saturate((fabsf(x)-.03f)/.97f); gIn.move.x=(x<0?-1:1)*m*(.65f+.35f*m); uiSteerV+=(gIn.move.x-uiSteerV)*(1-expf(-uiDt*48)); gIn.move.x=uiSteerV; }
  if(vc&&vc<4){ bool on=gIn.hopCharge>0||gIn.hop>0; if(gas>0){uiGasHold=gas;uiGasT=now;} else if(uiGasHold>0){ if(on&&now-uiGasT<.6)uiGasT=now; if(now-uiGasT<.35&&(on||uiJmpUp.x>.05f||fabsf(uiJmpUp.v)>1))gas=uiGasHold; else if(now-uiGasT>.6)uiGasHold=0; } }
  if(vc>=4){gas=std::max(0.f,uiLev);brk=std::max(0.f,-uiLev);} static double tk=0; if(uiGasP&&vc==1&&now-tk>.16-.09*gFeel.rpm){tk=now;plHaptic(HP_TICK);} gIn.gas=gas; gIn.brake=brk; gIn.look=uiLookQ*(1-expf(-uiDt*50)); uiLookQ-=gIn.look;
  uiSlide.to(vc?1:0,190,19); uiGasS.to(gas,700,30); uiBrkS.to(brk,700,30); uiHbS.to(uiHbP?1:0,420,18); uiBellS.to(0,260,7); uiRadS.to(0,300,16); uiLevS.to(uiLev,500,28); uiBdS.to(0,150,11); uiBdF.to(0,90,9); uiCrank+=uiDt*(2+gFeel.speed*1.3f)*(gas>0?1:0); } }
static std::vector<int> uiMb,uiMr,uiMa,uiMn; static std::vector<int> uiSp; static int uiSpMap=-1; static size_t uiSpN=0; struct UiSeg{v2 a,b;uint8_t k;}; static UiSeg uiSeg[260]; static int uiSegN=0; struct UiTz{float y0,y1,a0,b0,a1,b1;}; static UiTz uiTz[70]; static int uiTzN=0;
static v2 uiMapP; static double uiMapT=-9; static struct{v2 p;bool seen;} uiDot[40]; static int uiDotN=0; static int uiNear=-1;
static bool uiSeen(int k){return k<(int)gSpaetiSeen.size()&&gSpaetiSeen[k];}
static void uiMapBuild(){ v2 p{gPl.p.x,gPl.p.z}; uiMapP=p; uiMapT=plNow(); if(uiSpMap!=gMapId||uiSpN!=gMap.n.size()){uiSp.clear();uiSpMap=gMapId;uiSpN=gMap.n.size();for(int i=0;i<(int)uiSpN;i++)if(gMap.n[i].kind==ND_SPAETI)uiSp.push_back(i);}
  mapNear(p,180,uiMb,uiMr,uiMa,uiMn); uiSegN=uiTzN=uiDotN=0;
  for(int pass=0;pass<2;pass++)for(int id:uiMr){ const Road&r=gMap.r[id]; bool big=r.kind<=RD_STREET; if(big!=(pass==0)||r.kind==RD_SUBWAY||r.kind==RD_STEPS||r.kind==RD_SBAHN)continue;
    v2 a=r.p[0]; for(int j=1;j<r.n&&uiSegN<(pass?190:150);j++){ v2 b=r.p[j]; if(j<r.n-1&&len(b-a)<9)continue; v2 d=b-a; float t=saturate(dot(p-a,d)/std::max(dot(d,d),.01f)); if(len(a+d*t-p)<170)uiSeg[uiSegN++]={a-p,b-p,r.kind}; a=b; } }
  const float H=12; const int NR=26; static float xs[NR+1][16]; static int xn[NR+1];
  for(int id:uiMa){ const Area&A=gMap.a[id]; if(A.kind!=AR_WATER||A.n<3)continue; memset(xn,0,sizeof xn);
    for(int j=0;j<A.n;j++){ v2 a=A.p[j]-p,b=A.p[(j+1)%A.n]-p; if(a.y>b.y)std::swap(a,b); int k0=std::max(0,(int)ceilf(a.y/H+NR/2)),k1=std::min(NR,(int)ceilf(b.y/H+NR/2)-1); for(int k=k0;k<=k1;k++)if(xn[k]<16)xs[k][xn[k]++]=a.x+(b.x-a.x)*(((k-NR/2)*H-a.y)/(b.y-a.y)); }
    for(int k=0;k<=NR;k++)std::sort(xs[k],xs[k]+xn[k]);
    for(int k=0;k<NR;k++){ int n=std::min(xn[k],xn[k+1])/2; if(xn[k]!=xn[k+1])n=xn[k]>xn[k+1]?xn[k]/2:xn[k+1]/2; for(int j=0;j<n&&uiTzN<70;j++){ int q=xn[k]>j*2+1?k:k+1,w=xn[k+1]>j*2+1?k+1:k; if(xn[k]!=xn[k+1])q=w=xn[k]>xn[k+1]?k:k+1; float y0=(k-NR/2)*H; uiTz[uiTzN++]={y0,y0+H,xs[q][j*2],xs[q][j*2+1],xs[w][j*2],xs[w][j*2+1]}; } } }
  uiNear=-1; float bd=1e9f; for(int k=0;k<(int)uiSp.size();k++){ v2 q=gMap.n[uiSp[k]].p; float d=len(q-p); bool se=uiSeen(k); if(d<170&&uiDotN<40)uiDot[uiDotN++]={q,se}; if(!se&&d<bd){bd=d;uiNear=uiSp[k];} } }
static void uiMap(){ float s=uiS(),R=uiMapR,k=R/140; v2 C=uiMapQ; if(plNow()-uiMapT>.1||uiSpMap!=gMapId)uiMapBuild(); v2 p{gPl.p.x,gPl.p.z}; v3 f3=gCam.at-gCam.eye; v2 f=norm(v2{f3.x,f3.z}); if(f.x==0&&f.y==0)f={0,-1}; v2 rt{-f.y,f.x}; v2 off=uiMapP-p;
  auto T=[&](v2 q){q+=off;return v2{C.x+dot(q,rt)*k,C.y-dot(q,f)*k};}; float Rm=138;
  uiShadow(C.x-R,C.y-R,2*R,2*R,R,10*s,.3f); uiDisc(C.x,C.y,R+1*s,uiA(uiDark,.6f));
  for(int i=0;i<uiTzN;i++){ UiTz z=uiTz[i]; float h0=sqrtf(std::max(0.f,Rm*Rm-z.y0*z.y0)),h1=sqrtf(std::max(0.f,Rm*Rm-z.y1*z.y1)); if(fabsf(z.y0)>=Rm&&fabsf(z.y1)>=Rm)continue; z.a0=clampf(z.a0,-h0,h0);z.b0=clampf(z.b0,-h0,h0);z.a1=clampf(z.a1,-h1,h1);z.b1=clampf(z.b1,-h1,h1); if(z.b0-z.a0<.1f&&z.b1-z.a1<.1f)continue;
    if(fabsf(z.y0)>Rm)z.y0=z.y0<0?-Rm:Rm; if(fabsf(z.y1)>Rm)z.y1=z.y1<0?-Rm:Rm; uint32_t c=rgba8(70,130,175,210); v2 a=T({z.a0,z.y0}),b=T({z.b0,z.y0}),c2=T({z.b1,z.y1}),d=T({z.a1,z.y1}); uiQuad4({a.x,a.y,0,0,c},{b.x,b.y,0,0,c},{c2.x,c2.y,0,0,c},{d.x,d.y,0,0,c}); }
  for(int i=uiSegN-1;i>=0;i--){ v2 a=uiSeg[i].a+off,d=uiSeg[i].b-uiSeg[i].a; float A=dot(d,d),B=dot(a,d),D=B*B-A*(dot(a,a)-Rm*Rm); if(A<.01f||D<=0)continue; D=sqrtf(D); float t0=std::max(0.f,(-B-D)/A),t1=std::min(1.f,(-B+D)/A); if(t0>=t1)continue;
    v2 q0=T(uiSeg[i].a+d*t0),q1=T(uiSeg[i].a+d*t1),n=norm(q1-q0); int kd=uiSeg[i].k; float w=(kd==RD_MAIN?2.4f:kd==RD_STREET?1.5f:.8f)*s; uint32_t c=kd==RD_MAIN?rgba8(255,236,200,235):kd==RD_STREET?rgba8(235,225,215,170):kd==RD_TRAM?rgba8(225,90,80,130):rgba8(220,210,200,80); v2 m{-n.y*w,n.x*w};
    uiQuad4({q0.x+m.x,q0.y+m.y,0,1,c},{q1.x+m.x,q1.y+m.y,0,1,c},{q1.x-m.x,q1.y-m.y,0,-1,c},{q0.x-m.x,q0.y-m.y,0,-1,c}); }
  uiRing(C.x,C.y,R+.8f*s,1.6f*s,uiA(uiCream,.55f));
  if(uiNear>=0&&uiNear<(int)gMap.n.size()){ v2 d=T(gMap.n[uiNear].p-uiMapP)-C; float l=std::min(len(d),R-3*s); d=norm(d); for(float q=11*s;q<l;q+=6*s)uiLine(C.x+d.x*q,C.y+d.y*q,C.x+d.x*std::min(q+3*s,l),C.y+d.y*std::min(q+3*s,l),1.3f*s,uiA(uiYel,.75f)); }
  for(int i=0;i<uiDotN;i++){ v2 q=T(uiDot[i].p-uiMapP); if(len(q-C)>R-3*s)continue; uiDisc(q.x,q.y,3.8f*s,uiA(uiInk,.9f)); uiDisc(q.x,q.y,2.7f*s,uiDot[i].seen?uiGreen:uiYel); }
  if(uiNear>=0&&uiNear<(int)gMap.n.size()){ v2 d=T(gMap.n[uiNear].p-uiMapP)-C; if(len(d)>R-3*s){d=norm(d);v2 e{-d.y,d.x},t=C+d*(R+5*s),b=C+d*(R-2*s);uiTri(t,b+e*(4*s),b-e*(4*s),uiYel);} }
  float a=wrapPi(gPl.yaw-atan2f(f.x,-f.y)); v2 u{sinf(a),-cosf(a)},r{-u.y,u.x}; float z=6*s; uiDisc(C.x,C.y,8*s,uiA(uiInk,.55f)); uiTri(C+u*z,C-u*(z*.7f)+r*(z*.7f),C-u*(z*.3f),uiCream); uiTri(C+u*z,C-u*(z*.3f),C-u*(z*.7f)-r*(z*.7f),uiCream);
  v2 N{C.x+dot(v2{0,-1},rt)*(R+1.5f*s),C.y-dot(v2{0,-1},f)*(R+1.5f*s)}; uiDisc(N.x,N.y,6*s,uiDark); uiText(N.x,N.y-4.6f*s,8.5f*s,uiCream,"N",1); }

static void uiWheelDraw(v2 c,float R,float a,bool wood,float horn){ float s=uiS(); uint32_t L=wood?uiWo:uiLe,D=wood?uiWd2:uiLd; uiShadow(c.x-R,c.y-R,2*R,2*R,R,16*s,.0f); for(int k=0;k<(wood?6:3);k++){ float t=a+(wood?k*PI/3:(k==0?PI*.5f:k==1?-.12f:PI+.12f)); v2 d{cosf(t),sinf(t)},n{-d.y,d.x}; float w=(wood?6:11)*s; uiQ(c+d*(20*s)+n*w,c+d*(20*s)-n*w,c+d*(R-4*s)-n*(w*.7f),c+d*(R-4*s)+n*(w*.7f),wood?uiWo:uiMd,wood?uiWd2:rgb(48,50,56)); if(!wood)uiLine(c.x+d.x*34*s,c.y+d.y*34*s,c.x+d.x*(R-16*s),c.y+d.y*(R-16*s),1.6f*s,rgba8(210,212,218,120)); }
  uiRing(c.x,c.y,R,17*s,D); uiRing(c.x,c.y,R,12*s,L); uiArc(c.x,c.y,R+2.5f*s,PI*1.12f,PI*1.7f,2.6f*s,rgba8(255,236,214,95)); for(int k=0;k<40;k++){float t=a+k*2*PI/40,x=cosf(t),y=sinf(t);uiLine(c.x+x*(R-4.5f*s),c.y+y*(R-4.5f*s),c.x+x*(R-1*s),c.y+y*(R-1*s),1.1f*s,rgba8(230,200,160,wood?0:80));} v2 m{sinf(a),-cosf(a)}; if(!wood)uiLine(c.x+m.x*(R-6*s),c.y+m.y*(R-6*s),c.x+m.x*(R+6*s),c.y+m.y*(R+6*s),5*s,rgb(196,58,44));
  float h=(33-4*horn)*s; uiOrb(c.x,c.y,h,wood?uiBr:rgb(74,68,66),wood?uiBd:rgb(24,22,24)); uiRing(c.x,c.y,h*.8f,1.2f*s,rgba8(230,225,215,90)); }
static void uiPedalDraw(float x,float y,float w,float h,float p){ float s=uiS(),dn=p*15*s,in=p*w*.09f; v2 a{x+in,y+dn},b{x+w-in,y+dn},c{x+w+3*s-in*.3f,y+h+dn*.25f},d{x-3*s+in*.3f,y+h+dn*.25f}; uiShadow(x,y+8*s,w,h,8*s,12*s,.45f*(1-.6f*p)); float k=1-.28f*p; uiQ(a+v2{0,6*s},b+v2{0,6*s},c+v2{0,7*s},d+v2{0,7*s},rgb(30,31,35),rgb(18,18,21)); uiQ(a,b,c,d,shade(uiMe,k),shade(uiMd,k)); int n=(int)(h/(13*s)); for(int i=0;i<n;i++){ float t=(i+.6f)/n; v2 l=lerp(a,d,t),r=lerp(b,c,t); uiLine(l.x+8*s,l.y,r.x-8*s,r.y,5*s,rgb(26,26,30)); uiLine(l.x+9*s,l.y-1.6f*s,r.x-9*s,r.y-1.6f*s,1.1f*s,rgba8(255,255,255,90)); } uiLine(a.x+2*s,a.y+s,b.x-2*s,b.y+s,1.6f*s,rgba8(255,250,240,150)); }
static void uiBoardDraw(v2 c,float a,float flip,float k){ float s=uiS()*k,L=58*s; int f=uiN; float cy=cosf(flip),W=std::max(3*s,fabsf(cy)*13*s); bool bot=cy<0; for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)uiOrb(c.x+i*34*s,c.y+j*(W+1*s),5.2f*s,uiCream,rgb(150,140,124)); v2 p[2]={{c.x-L+W,c.y},{c.x+L-W,c.y}}; uiStroke(p,2,2*W+3*s,uiWo); uiStroke(p,2,2*W,bot?rgb(205,70,48):rgb(34,33,36)); if(bot)uiStroke(p,2,W*.5f,uiYel); else for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)for(int m=0;m<2;m++)uiDisc(c.x+i*(30+m*8)*s,c.y+j*W*.35f,1.2f*s,uiMe); uiXf(f,c,a,1); }
static void uiActionIcon(v2 c,float r,uint32_t k){
  float w=r*.17f; bool shop=gState==GS_SHOP;
  if(!shop&&gPromptKind=='q'){ uiLine(c.x-r*.8f,c.y+r*.05f,c.x+r*.8f,c.y+r*.05f,w*1.3f,k); uiLine(c.x-r*.8f,c.y-r*.45f,c.x+r*.8f,c.y-r*.45f,w*1.3f,k); for(int i=-1;i<=1;i+=2)uiLine(c.x+i*r*.55f,c.y-r*.5f,c.x+i*r*.55f,c.y+r*.62f,w,k); return; }
  int icon=!strncmp(gPrompt,"Get",3)||!strncmp(gPrompt,"Leave",5)||!strncmp(gPrompt,"Exit",4)||gPromptKind=='e'?UI_DOOR:shop||gPromptKind=='s'?UI_BOTTLE:gPromptKind=='u'?UI_U:gPromptKind=='t'?UI_TRAM:gPromptKind=='b'||gPromptKind=='v'?uiRideIcon():-1;
  if(icon>=0){ uiIcon(icon,c.x,c.y,r,k); return; }
  v2 kite[4]={{c.x+r*.25f,c.y-r},{c.x+r*.85f,c.y-r*.25f},{c.x,c.y+r*.45f},{c.x-r*.45f,c.y-r*.4f}}; uiStroke(kite,4,w,k,true); uiLine(kite[0].x,kite[0].y,kite[2].x,kite[2].y,w*.7f,k); v2 tail[4]={kite[2],{c.x-r*.35f,c.y+r*.5f},{c.x-r*.4f,c.y+r*.85f},{c.x-r*.8f,c.y+r*.95f}}; uiStroke(tail,4,w,k);
}
static void uiActionDraw(){
  UiAction a=uiAction(); if(!a.on)return; float s=uiS(),cy=a.box.y+a.box.h*.5f; const UiBtn&b=a.box;
  uiShadow(b.x,b.y+2*s,b.w,b.h,27*s,14*s,.35f); uiPanel(b.x,b.y,b.w,b.h,27*s,rgba8(247,245,239,244)); uiDisc(b.x+28*s,cy,19*s,mnuAccent); uiActionIcon({b.x+28*s,cy},11*s,mnuOnAccent);
  menuTextMid(b.x+56*s,cy,17*s,rgb(24,26,34),a.name,0,b.w-74*s,true);
}
static void uiPauseDraw(float alpha){
  float s=uiS(); v2 c=uiPauseC(); int from=uiN; uiShadow(c.x-22*s,c.y-22*s,44*s,44*s,22*s,8*s,.3f); uiDisc(c.x,c.y,22*s,rgba8(17,19,25,170)); for(int k=-1;k<=1;k+=2)uiPanel(c.x+k*5.5f*s-2.2f*s,c.y-8.5f*s,4.4f*s,17*s,2.2f*s,mnuText); uiFade(from,alpha);
}
static float uiAirL=0; static void uiStroke2(v2 a,v2 b,float w,uint32_t c){v2 p[2]={a,b};uiStroke(p,2,w,c);}
static void uiShoe(v2 c,float k,float sq){ float s=uiS()*k; uiStroke2({c.x,c.y+20*s},{c.x,c.y-20*s*sq},27*s,rgb(244,240,230)); uiStroke2({c.x,c.y+20*s},{c.x,c.y-19*s*sq},22*s,rgb(196,58,44)); uiStroke2({c.x,c.y-20*s*sq},{c.x,c.y-23*s*sq},19*s,rgb(244,240,230)); uiStroke2({c.x,c.y+16*s},{c.x,c.y+22*s},13*s,rgb(42,30,30)); for(int i=0;i<4;i++)uiLine(c.x-6*s,c.y+(4-i*6)*s*sq,c.x+6*s,c.y+(2-i*6)*s*sq,2*s,uiCream); }
static void uiJumpDraw(int vc,bool sk){ float s=uiS(),T=(float)fmod(plNow(),628.3185); v2 J=uiJmpP(); uiJmp.to(uiJmpC,700,uiJmpC>0?44:18); uiJmpUp.to(0,130,13); uiStepS.to(0,260,13); uiAirL+=((uiAirUi?1.f:0.f)-uiAirL)*saturate(uiDt*14); float c=clampf(uiJmp.x,-.25f,1.1f),br=uiJmpC>0?0:.022f*sinf(T*2.1f),up=std::max(0.f,uiJmpUp.x)*62*s,air=uiAirL; bool night=gWorld.night>.02f; int f0=uiN;
  uiGlow(J.x,J.y+8*s,74*s,rgb(8,8,12),.42f); uiDisc(J.x,J.y,46*s*(1+br),uiA(rgb(24,24,30),.38f)); uiRing(J.x,J.y,46*s*(1+br),1.4f*s,uiA(uiCream,.42f+.5f*(uiJmpC>0?1:0)));
  if(c>.01f&&air<.5f){ int n=(int)(saturate(uiJmpC)*14+.5f); uiGlow(J.x,J.y,(60+26*c)*s,rgb(255,200,110),.34f*saturate(c)); for(int i=0;i<14;i++){ float a=-PI*.5f+(i+.12f)*2*PI/14; uiArc(J.x,J.y,(52+3*c)*s,a,a+2*PI/14*.76f,4.2f*s,i<n?(i>11?rgb(255,120,60):uiMix(rgb(255,236,190),rgb(255,190,80),i/12.f)):uiA(uiCream,.16f)); } }
  if(air<.98f){ int f=uiN; if(vc){
      float h=(66-34*saturate(c)+(c<0?-c*50:0))*s,w=25*s,y1=J.y+31*s,y0=y1-h; uiPanel(J.x-31*s,y1-2*s,62*s,8*s,4*s,rgb(52,54,60)); const int N=4; float lw=std::min(7*s,(h-6*s)/N*.5f); for(int i=0;i<N;i++){float a=y1-2*s-(h-6*s)*i/N,b=y1-2*s-(h-6*s)*(i+.5f)/N;uiLine(J.x+w,b,J.x-w,y1-2*s-(h-6*s)*(i+1)/N,lw*.8f,rgb(58,61,70));(void)a;} for(int i=0;i<N;i++){float a=y1-2*s-(h-6*s)*i/N,b=y1-2*s-(h-6*s)*(i+.5f)/N;uiLine(J.x-w,a,J.x+w,b,lw,uiMix(rgb(168,172,180),rgb(255,150,70),.6f*saturate(c)));uiLine(J.x-w*.8f,a-lw*.2f,J.x+w*.7f,b-lw*.2f,lw*.24f,rgba8(255,255,255,170));} uiPanel(J.x-33*s,y0-6*s,66*s,10*s,5*s,rgb(206,60,44)); uiPanel(J.x-29*s,y0-5*s,58*s,2.6f*s,1.3f*s,rgba8(255,255,255,110)); }
    else if(sk){ uiBoardDraw(J,-PI*.5f,uiBdF.x*3,.80f); float L=47*s,q=saturate(c); for(int i=f;i<uiN;i++){ float t=clampf((J.y-uiBuf[i].y)/L,-1,1); uiBuf[i].x=J.x+(uiBuf[i].x-J.x)*(1.35f+.42f*c*t); uiBuf[i].y+=t>0?-7*s*c*t:-9*s*c*(-t); if(q>.02f)uiBuf[i].rgba=shade(uiBuf[i].rgba,1+(t>0?.22f:-.42f)*q*fabsf(t)); } }
    else { float q=1-.22f*c; uiShoe({J.x-15*s,J.y+3*s*c},.92f,q); uiShoe({J.x+15*s,J.y+3*s*c},.92f,q); }
    uiXf(f,J,0,1+br+up/(210*s),{0,-up}); uiFade(f,1-air); }
  if(air>.02f){ int f=uiN; float hit=saturate(1-(float)(plNow()-uiAirT)*2.2f); for(int i=0;i<4;i++){ float a=i*PI*.5f; v2 d{cosf(a),sinf(a)},n{-d.y,d.x}; float on=dot(d,uiLast2)>.7f?hit:0; uiArc(J.x,J.y,(36+7*on)*s,a-.6f,a+.6f,(4.5f+3*on)*s,uiMix(uiA(uiCream,.8f),uiYel,on)); v2 e=J+d*((22+6*on+2*sinf(T*6))*s); v2 p[3]={e-d*(5*s)+n*(6*s),e,e-d*(5*s)-n*(6*s)}; uiStroke(p,3,2.4f*s,uiMix(uiCream,uiYel,on)); } uiFade(f,air); }
  if(!vc){ v2 B=uiStepC(); float z=1+.10f*uiStepS.x; int f=uiN; uiGlow(B.x,B.y+4*s,46*s,rgb(8,8,12),.36f); uiDisc(B.x,B.y,28*s,uiA(rgb(24,24,30),.38f)); uiRing(B.x,B.y,28*s,1.2f*s,uiA(uiCream,.4f)); if(sk){uiShoe({B.x-7.5f*s,B.y},.46f,1);uiShoe({B.x+7.5f*s,B.y},.46f,1);} else uiBoardDraw(B,-PI*.25f,uiBdF.x*3,.44f); uiXf(f,B,.12f*uiStepS.x,z); }
  if(night){float k=1-.3f*gWorld.night;for(int i=f0;i<uiN;i++)uiBuf[i].rgba=shade(uiBuf[i].rgba,k);} }
static void uiHud(){ float s=uiS(); double now=plNow(); float R=uiR(),idle=1-smoothstep(4,5.5f,(float)(now-uiTouchT)); char t[96]; bool shop=gState==GS_SHOP; int vc=gCamMode?0:uiVc(); bool foot=!shop&&!vc&&!trRiding()&&gPl.mode<=MD_SKATE;
  if(gCamMode&&!shop){ v2 S=uiShutC(); static UiSp sp; bool d=false; for(int r:uiRole)d|=r==UR_SHUT; sp.to(d?1:0,600,22); uiRing(S.x,S.y,33*s,2.5f*s,uiCream); uiOrb(S.x,S.y,(27-5*sp.x)*s,rgb(255,252,244),rgb(214,206,192)); uiX(uiPauseC()); return; }
  static float da=0; static v2 dp{0,0}; bool st=uiStick>=0; da+=((st?1.f:0.f)-da)*saturate(uiDt*(st?18:9)); if(st)dp=uiStickP; if(da>.02f){ v2 o=st?uiStickO:lerp(uiStickO,dp,1-da),d=dp-o; float l=len(d),m=saturate(l/(58*s)); uint32_t w=rgb(255,226,170); for(int i=0;i<9;i++){float k=i/8.f;v2 p=o+d*k;uiGlow(p.x,p.y,lerp(15,34,k*k)*s,w,(.06f+.10f*m)*da);} if(l>4*s){v2 n=v2{-d.y,d.x}*(1/l); uiQ(o+n*(3*s),o-n*(3*s),dp-n*(13*s),dp+n*(13*s),uiA(w,0),uiA(w,(.16f+.2f*m)*da));} uiGlow(dp.x,dp.y,(30+14*m)*s,rgb(255,246,224),(.35f+.4f*m)*da); uiDisc(dp.x,dp.y,(9+3*m)*s,uiA(rgb(255,250,238),(.45f+.4f*m)*da)); }
  float in=vc?uiSlide.x:0; if(vc){ int f=uiN; v2 H=uiHubC(vc); float a=uiRotS.x,v=fabsf(vehSpeed(gPl.veh))*3.6f,horn=saturate(1-(float)(now-uiHornT)*5); snprintf(t,96,"%d",(int)(v+.5f));
    if(vc==1||vc==5){ uiGlow(H.x,H.y,190*s,rgb(8,8,12),.45f); uiWheelDraw(H,102*s,a,vc==5,horn); float o=uiWt;uiWt=.62f;uiShText(H.x,H.y-76*s,25*s,uiCream,t,1);uiWt=o; }
    else if(vc<4){ int g=uiN; float bw=94*s; uiGlow(H.x,H.y+10*s,150*s,rgb(8,8,12),.4f); v2 b[6]={{H.x-bw,H.y+16*s},{H.x-bw*.72f,H.y+2*s},{H.x-bw*.25f,H.y-5*s},{H.x+bw*.25f,H.y-5*s},{H.x+bw*.72f,H.y+2*s},{H.x+bw,H.y+16*s}}; uiStroke(b,6,10*s,uiMd); uiStroke(b,6,5*s,uiMe); for(int k=0;k<5;k+=4)uiLine(b[k].x,b[k].y,b[k+1].x,b[k+1].y,17*s,vc==2?uiLe:rgb(32,34,38)); for(int k=0;k<5;k+=4)for(int j=1;j<5;j++){v2 p=lerp(b[k],b[k+1],j/5.f);uiLine(p.x,p.y-6*s,p.x,p.y+6*s,1.2f*s,rgba8(0,0,0,120));}
      v2 B{H.x+30*s,H.y-17*s}; uiOrb(B.x,B.y,15*s,rgb(255,255,255),rgb(116,122,132)); uiArc(B.x,B.y,10*s,PI*1.1f,PI*1.6f,1.6f*s,rgba8(255,255,255,200)); float la=.5f+uiBellS.x*.9f; uiLine(B.x+cosf(la)*14*s,B.y+sinf(la)*14*s,B.x+cosf(la)*25*s,B.y+sinf(la)*25*s,4*s,uiMd); uiXf(g,H,a*.38f,1); float o=uiWt;uiWt=.62f;uiShText(H.x-26*s,H.y-44*s,24*s,uiCream,t,1);uiWt=o; }
    if(vc==1){ uiPedalDraw(R-230*s,gH-122*s,68*s,104*s,uiGasS.x); uiPedalDraw(R-332*s,gH-94*s,82*s,72*s,uiBrkS.x); v2 h=uiHbC(); float la=-PI+.28f+.62f*uiHbS.x; v2 pv{R+4*s,h.y+34*s},e=pv+v2{cosf(la),sinf(la)}*(74*s); uiLine(pv.x,pv.y,e.x,e.y,12*s,uiLd); v2 g=lerp(pv,e,.45f); uiLine(g.x,g.y,e.x,e.y,16*s,uiLe); uiLine(g.x,g.y-4*s,e.x,e.y-4*s,2*s,rgba8(255,230,200,90)); uiOrb(e.x,e.y,6*s,uiMe,uiMd);
      v2 K=uiRadC2(); uiOrb(K.x,K.y,19*s,rgb(98,94,92),rgb(26,25,27)); for(int k=0;k<=RADIO_COUNT;k++){float z=PI*.75f+PI*1.5f*k/RADIO_COUNT;uiDisc(K.x+cosf(z)*25*s,K.y+sinf(z)*25*s,1.6f*s,k==gRadio?rgb(255,170,60):rgba8(255,240,220,110));} float z=PI*.75f+PI*1.5f*(gRadio-uiRadS.x*.1f)/RADIO_COUNT; uiLine(K.x+cosf(z)*8*s,K.y+sinf(z)*8*s,K.x+cosf(z)*15*s,K.y+sinf(z)*15*s,2.4f*s,uiCream);
      float q=(float)(now-uiRadT),al=saturate(q*8)*(1-smoothstep(1.1f,1.7f,q)); if(q<1.1f)al=1; if(al>.01f){const char*n=gRadio?auRadioName(gRadio):"- - -";if(!n)n="";float w=uiTextW(14*s,n)+26*s;uiPanel(K.x+34*s,K.y-15*s,w,30*s,4*s,uiA(rgb(28,18,10),.92f*al));uiGlow(K.x+34*s+w*.5f,K.y,w*.6f,rgb(255,140,40),.16f*al);uiText(K.x+47*s,K.y-7*s,14*s,uiA(rgb(255,176,74),al),n);} }
    else if(vc<4){ v2 C{R-222*s,gH-76*s}; float p=uiGasS.x; if(vc==2){ uiGlow(C.x,C.y,90*s,rgb(8,8,12),.4f); float z=uiCrank; uiRing(C.x,C.y,34*s,5*s,uiMd); uiRing(C.x,C.y,34*s,2*s,uiMe); for(int k=0;k<20;k++){float y=z+k*PI/10;uiDisc(C.x+cosf(y)*38*s,C.y+sinf(y)*38*s,2.2f*s,uiMe);} for(int k=0;k<2;k++){v2 e=C+v2{cosf(z+k*PI),sinf(z+k*PI)}*(48*s);uiLine(C.x,C.y,e.x,e.y,7*s,k?uiMd:uiMe);uiPanel(e.x-20*s,e.y-(8-2*p)*s,40*s,16*s,5*s,rgb(30,30,34));for(int j=-1;j<=1;j++)uiLine(e.x+j*11*s-3*s,e.y,e.x+j*11*s+3*s,e.y,2*s,rgb(240,150,50));} uiOrb(C.x,C.y,9*s,uiMe,uiMd); }
        else { uiLine(C.x+60*s,C.y+22*s,C.x-20*s,C.y+22*s,24*s,rgb(30,31,35)); float y=C.y+4*s+p*18*s; uiLine(C.x-4*s,C.y+18*s,C.x-24*s,y,13*s,rgb(120,205,80)); uiOrb(C.x-26*s,y,13*s,rgb(180,240,120),rgb(64,130,44)); }
      v2 b{R-338*s,gH-54*s}; float z=uiBrkS.x*.35f; uiLine(b.x+34*s,b.y+14*s,b.x-30*s,b.y+14*s,13*s,uiLd); v2 e{b.x-34*s,b.y-20*s+z*60*s}; uiLine(b.x+28*s,b.y-2*s,e.x,e.y,8*s,uiMd); uiLine(b.x+28*s,b.y-3.5f*s,e.x,e.y-1.5f*s,3*s,uiMe); }
    else { v2 C{R-(vc==4?72:212)*s,gH-112*s}; bool wd=vc==5; uiShadow(C.x-28*s,C.y-88*s,56*s,176*s,16*s,10*s,.4f); uiPanel(C.x-28*s,C.y-88*s,56*s,176*s,16*s,wd?uiWd2:rgb(40,42,46)); uiPanel(C.x-25*s,C.y-85*s,50*s,170*s,14*s,wd?uiWo:rgb(66,69,75)); uiLine(C.x,C.y-66*s,C.x,C.y+66*s,8*s,rgb(16,15,16)); for(int k=-5;k<=5;k++)uiLine(C.x+13*s,C.y+k*13*s,C.x+(k?18:21)*s,C.y+k*13*s,1.4f*s,uiA(uiCream,.6f)); float y=C.y-uiLevS.x*62*s; uiLine(C.x,C.y+(y-C.y)*.6f,C.x,y,9*s,uiMd); uiShadow(C.x-22*s,y-10*s,44*s,20*s,10*s,8*s,.4f); uiOrb(C.x,y,21*s,wd?rgb(214,60,44):uiBr,wd?rgb(110,22,18):uiBd); if(vc==4){float o=uiWt;uiWt=.62f;uiShText(C.x-44*s,gH-46*s,24*s,uiCream,t,2);uiWt=o;} }
    if(gWorld.night>.02f){float k=1-.42f*gWorld.night;for(int i=f;i<uiN;i++)uiBuf[i].rgba=shade(uiBuf[i].rgba,k);}
    uiXf(f,{0,0},0,1,{0,(1-in)*190*s}); uiFade(f,lerp(.4f,1,idle)); }
  bool sport=spActive()!=SP_NONE;
  if((foot||(vc&&vc!=4))&&!shop&&!sport&&idle>.01f){ int f=uiN; uiJumpDraw(vc,foot&&gPl.mode==MD_SKATE); uiFade(f,idle); }
  uiActionDraw();
  if(gFun.map&&!shop&&!uiMapOn&&gState==GS_PLAY&&!trRiding()){ uiMapR=40*s; uiMapQ=uiMiniC(); int f=uiN; uiMap(); uiFade(f,lerp(.6f,1,idle)); uiFlush(); }
  uiPauseDraw(lerp(.6f,1,idle));
  static UiSp ms; ms.to(uiMapOn?1:0,260,22); if(ms.x>.03f&&!shop){ uiMapR=130*s*std::max(.05f,ms.x); uiMapQ={gW*.5f,gH*.56f}; uiMap(); }
  for(auto&e:uiFxs){ float q=(float)(now-e.t); if(q<0||q>.55f||e.t==0)continue; float k=1-q/.55f,g=1-k*k; uint32_t c=uiA(rgb(255,238,200),k*.9f); if(e.k==2){v2 a=e.p+e.d*(g*120*s),b=e.p+e.d*(g*g*110*s);uiLine(b.x,b.y,a.x,a.y,(5*k+1)*s,c);uiGlow(a.x,a.y,30*s,rgb(255,230,170),.5f*k);} else {uiRing(e.p.x,e.p.y,(20+g*(e.k?74:44))*s,(4*k+.6f)*s,c);if(e.k)for(int i=0;i<8;i++){float a=i*PI/4+.3f;uiLine(e.p.x+cosf(a)*(30+g*52)*s,e.p.y+sinf(a)*(30+g*52)*s,e.p.x+cosf(a)*(36+g*66)*s,e.p.y+sinf(a)*(36+g*66)*s,2*k*s,c);}} }
  static float pt=9; static char ls[64]=""; static float lt=0; static v2 mp; if(gTrick[0]&&(gTrickT>lt+.05f||strncmp(ls,gTrick,63))){pt=0;strncpy(ls,gTrick,63);v2 q;if(uiProj(gPl.p+v3{0,.3f,0},q))mp={clampf(q.x+90*s,gW*.3f,gW*.72f),clampf(q.y-40*s,gH*.3f,gH*.72f)};else mp={gW*.6f,gH*.5f};} lt=gTrickT; pt+=uiDt; if(pt<1.6f&&ls[0]&&!shop){ int f=uiN; float d=saturate((pt-.8f)/.8f),k=1+.35f*expf(-pt*14)*cosf(pt*30); float o=uiWt; uiWt=1.9f; uiText(mp.x,mp.y-13*s,26*s,rgba8(20,16,20,190),ls,1); uiWt=1.35f; uiText(mp.x,mp.y-13*s,26*s,rgb(255,232,120),ls,1); uiWt=o; float w=uiTextW(26*s,ls); for(int i=0;i<7;i++){float x=mp.x-w*.45f+w*.9f*i/6;float l=d*(18+17*((i*37)%5))*s;if(l>1)uiLine(x,mp.y+6*s,x,mp.y+6*s+l,2.2f*s,rgb(255,232,120));} uiXf(f,mp,-.12f,k,{0,d*d*14*s}); uiFade(f,1-d*d); }
  if(sport&&!shop){ uiFlush(); spUi(); } }
extern int mnNextArea;
static bool uiLoadPlace(){
  const int place=mnNextArea>=0?mnNextArea:mnArea;
  if(place==PL_ALEX||place==PL_KOTTI||place<0||place>=PL_COUNT)return false;
  const float s=uiS(),left=gInsetL+90*s,right=uiR()-90*s,y=gH*.56f;
  uiBack(1);
  uiBold(left,y-64*s,34*s,uiCream,mnuPlaces[place]);
  uiLine(left,y,right,y,5*s,uiA(uiCream,.16f));
  if(gLoad>.001f)uiLine(left,y,lerp(left,right,saturate(gLoad)),y,5*s,uiYel);
  return true;
}
static void uiLoad(){ if(uiLoadPlace())return; float s=uiS(); uiBack(1); static const char*st[]={"Gesundbrunnen","Voltastr.","Bernauer Str.","Rosenthaler Platz","Weinmeisterstr.","Alexanderplatz","Jannowitzbrücke","Heinrich-Heine-Str.","Moritzplatz","Kottbusser Tor","Schönleinstr.","Hermannplatz"}; const int n=12;
  float L=gInsetL+90*s,R=uiR()-90*s,y=gH*.56f,p=saturate(gLoad); uiIcon(UI_U,L-6*s,gH*.2f,20*s,uiCream); uiBold(L+28*s,gH*.2f-14*s,28*s,uiCream,"U8"); uiText(L+82*s,gH*.2f-8*s,16*s,uiA(uiCream,.7f),"Zurückbleiben, bitte.");
  uiLine(L,y,R,y,5*s,uiA(uiCream,.16f)); if(p>.001f)uiLine(L,y,L+(R-L)*p,y,5*s,rgb(62,112,190));
  for(int i=0;i<n;i++){ float t=(float)i/(n-1),x=L+(R-L)*t; bool on=p>=t-.001f; uiDisc(x,y,6*s,on?uiCream:rgb(90,84,92)); uiDisc(x,y,3.6f*s,on?rgb(62,112,190):rgb(34,32,38)); float yy=i&1?y+18*s+(i&2?17*s:0):y-30*s-(i&2?17*s:0); uiText(x,yy,12*s,uiA(uiCream,on?.95f:.4f),st[i],1); }
  float x=L+(R-L)*p; uiPanel(x-24*s,y-8*s,48*s,16*s,5*s,uiYel); for(int k=0;k<4;k++)uiPanel(x-20*s+k*10.5f*s,y-5*s,8.5f*s,6*s,1.5f*s,uiInk); }
static void uiShotScene(){
  const char*name=getenv("UIDEMO"); if(!name)return;
  for(int k=0;k<MS_COUNT;k++)if(!strcasecmp(name,mnuSections[k])){ gMenu.base=GS_PAUSE; gMenu.section=k; gState=menuState(); }
  if(const char*tab=getenv("UITAB"))gMenu.page=gMenu.lookTab=atoi(tab);
  if(!strcmp(name,"action")){ strcpy(gPrompt,"Take Lime bike"); gPromptKind='b'; }
}
void uiDraw(){
  if(gW<=0||gH<=0)return; uiN=0; if(!uiFontOk)uiFontInit(); if(gShotMode)uiShotScene();
  if(uiLive(gState)&&gMenu.open>0){ gMenu.open=std::max(0.f,gMenu.open-uiDt/.18f); gRdBlur=.92f*gMenu.open; }
  if(menuShown(gState))menuDraw(); else if(gState==GS_LOAD)uiLoad(); else if(gState==GS_ALBUM)uiX(uiPauseC()); else uiHud();
  uiFlush();
}
