// Called after RpWidget has finished its normal paint event. Nothing is written
// to the stored messages or their entities.
void Chat::paint(QPaintEvent *event){
    reset();
    auto totals=enabled("reactions"), glow=enabled("halo") && hoverEnabled && hover.x()>=0;
    auto shade=enabled("vignette")?strength:0;
    if(!inner || !last || !(totals||glow||shade))return;
    auto visible=inner->visibleRegion().boundingRect();
    if(visible.isEmpty())return;
    auto clip=visible.intersected(event->rect());
    if(clip.isEmpty())return;
    QPainter p(inner.data());
    if(!p.isActive())return;
    p.setRenderHint(QPainter::Antialiasing);
    if(shade) {
        auto fade=[&](QPoint a,QPoint b){
            QLinearGradient g(a,b);
            g.setColorAt(0,QColor(11,17,40,shade));
            g.setColorAt(1,QColor(11,17,40,0));
            p.fillRect(clip,g);
        };
        auto corner=visible.topLeft(), end=visible.bottomRight();
        int w=std::min(104,visible.width()/5);
        if(w>0){
            fade(corner,corner+QPoint(w,0));
            fade(end,end-QPoint(w,0));
            fade(corner,corner+QPoint(0,w));
            fade(end,end-QPoint(0,w));
        }
    }
    if(!glow&&!totals)return;
    auto draw=[&](HistoryView::Element *v,int y){
        if(y<0||!v->data()->isRegular()||v->height()<1||v->isHiddenByGroup())return;
        auto bubble=v->countGeometry().translated(0,y);
        if(bubble.isEmpty()||!bubble.intersects(clip))return;
        if(glow && bubble.contains(hover)){
            p.setBrush(Qt::NoBrush);
            for(auto radius:{4,2}){
                p.setPen(QPen(QColor(48,212,195,radius==4?65:214),radius));
                p.drawRoundedRect(bubble.adjusted(-2,-2,2,2),13,13);
            }
        }
        if(!totals)return;
        int64 total=0;
        for(auto &r:v->data()->reactions())total+=r.count;
        if(total<1)return;
        auto label=q("Σ "+std::to_string(total));
        const int width=p.fontMetrics().horizontalAdvance(label)+16;
        int x=bubble.right()+6;
        if(x+width>visible.right())x=std::max(3,bubble.left()-width-6);
        QRect badge(x,bubble.bottom()-24,width,23);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(24,56,70,230));
        p.drawRoundedRect(badge,11,11);
        p.setPen(QColor(181,255,227));
        p.drawText(badge,Qt::AlignCenter,label);
    };
    if(modern){
        auto list=static_cast<Sections::List*>(inner.data());
        const int offset=Sections::top(list);
        const auto &views=Sections::items(list);
        auto it=std::lower_bound(views.begin(),views.end(),clip.top()-offset,
            [](auto v,int y){return v->y()<y;});
        if(it!=views.begin())--it;
        for(;it!=views.end();++it){
            auto v=it->get();
            int y=offset+v->y();
            if(y>clip.bottom())break;
            draw(v,y);
        }
    } else if(!last->blocks.empty()){
        auto legacyList=static_cast<HistoryInner*>(inner.data());
        auto v=legacyList->findViewForPinnedTracking(clip.top()).first;
        for(int count=0;v && count<256;v=v->nextInBlocks(),++count){
            auto y=legacyList->itemTop(v);
            if(y>clip.bottom())break;
            draw(v,y);
        }
    }
}

QImage renderImage(const J &r,History *history=nullptr){
    const auto kind=get(r,"image");
    QImage frame;
    auto canvas=[](int width,int height){return QImage(width,height,QImage::Format_ARGB32_Premultiplied);};
    if(kind=="frame"){
        auto clip=QGuiApplication::clipboard()->image();
        if(clip.isNull())return {};
        clip.setDevicePixelRatio(1);
        if(clip.width()>2400||clip.height()>2400)
            clip=clip.scaled(QSize(2400,2400),Qt::KeepAspectRatio,Qt::SmoothTransformation);
        frame=canvas(std::max(480,clip.width()+104),clip.height()+154);
        QPainter p(&frame);
        QLinearGradient g(0,0,frame.width(),frame.height());
        g.setColorAt(0,QColor(33,46,87));g.setColorAt(1,QColor(10,114,112));
        p.fillRect(frame.rect(),g);
        auto x=(frame.width()-clip.width())/2;
        p.fillRect(x-3,45,clip.width()+6,clip.height()+6,QColor(207,252,239));
        p.drawImage(QPoint(x,48),clip);
        p.setPen(Qt::white);
        QFont f=p.font();f.setPixelSize(25);p.setFont(f);
        p.drawText(QRect(24,frame.height()-85,frame.width()-48,72),Qt::AlignCenter,q(get(r,"caption")));
    } else if(kind=="palette"){
        auto colors=r.at("colors").get<std::vector<S>>();
        if(colors.empty()||colors.size()>10)return {};
        frame=canvas(900,70+int(colors.size())*112);
        QPainter p(&frame);
        p.fillRect(frame.rect(),QColor(18,25,40));
        QFont f=p.font();f.setPixelSize(30);p.setFont(f);
        int y=35;
        for(auto &hex:colors){
            auto c=QColor::fromString(q(hex));
            p.fillRect(35,y,830,104,c);
            auto lin=[](double n){return n<=.04045?n/12.92:std::pow((n+.055)/1.055,2.4);};
            double lum=.2126*lin(c.redF())+.7152*lin(c.greenF())+.0722*lin(c.blueF());
            auto dark=lum>.179;
            p.setPen(dark?Qt::black:Qt::white);
            auto contrast=dark?(lum+.05)/.05:1.05/(lum+.05);
            p.drawText(QRect(66,y,775,104),Qt::AlignVCenter,q(hex+"     "+std::to_string(contrast).substr(0,4)+" : 1"));
            y+=112;
        }
    } else {
        return renderTikTokFrame(r,history);
    }
    return frame;
}
void Chat::image(const J &r){
    auto frame=renderImage(r,history());
    if(frame.isNull()){
        show(get(r,"image")=="frame"?"Сначала скопируйте снимок в буфер обмена.":"Выберите более короткую цитату.");
        return;
    }
    if(!field){
        QGuiApplication::clipboard()->setImage(frame);
        show("В этом чате нельзя отправить вложение. Изображение скопировано в буфер обмена.");
        return;
    }
    QMimeData content;
    content.setImageData(frame);
    const auto accepted=modern?modern->confirmSendingFiles(&content):legacy()->confirmSendingFiles(&content);
    if(!accepted)show("В этом чате нельзя прикрепить изображение.");
}
