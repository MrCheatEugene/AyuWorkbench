namespace Quote {
using Image=QImage;
constexpr auto Format=QImage::Format_ARGB32_Premultiplied;
void rounded(QPainter &p,const QRect &box,QImage image,int percent,bool crop=true){
    if(box.isEmpty()||image.isNull())return;
    if(!crop){
        auto size=image.size().scaled(box.size(),Qt::KeepAspectRatio);
        auto fit=QRect(QPoint(),size);
        fit.moveCenter(box.center());
        rounded(p,fit,image,percent);
        return;
    }
    const auto sourceSize=box.size().scaled(image.size(),Qt::KeepAspectRatio);
    QRect from(QPoint(),sourceSize);
    from.moveCenter(image.rect().center());
    p.save();
    if(percent){
        const auto radius=std::min(box.width(),box.height())*percent/200.;
        QPainterPath path;
        path.addRoundedRect(QRectF(box),radius,radius);
        p.setClipPath(path);
    }
    p.drawImage(box,image,from);
    p.restore();
}
QImage background(const Config &c,QImage source,QSize size,uint32_t seed,bool forced){
    const int style=forced?0:c.n("bg_style");
    const int filter=c.n("bg_filter");
    std::mt19937 rng(seed);
    QImage base(size,Format);
    base.fill(c.color("custom_bg_color"));
    {
        QPainter paint(&base);
        paint.setRenderHint(QPainter::SmoothPixmapTransform);
        if(style==6||(style!=5&&source.isNull()&&c.n("use_random_bg"))){
            QLinearGradient g(0,0,size.width(),size.height());
            auto hue=int(seed%360);
            g.setColorAt(0,style==6?c.color("bg_gradient_color1"):QColor::fromHsv(hue,158,240));
            g.setColorAt(1,style==6?c.color("bg_gradient_color2"):QColor::fromHsv((hue+78)%360,190,154));
            paint.fillRect(base.rect(),g);
        }else if(style!=5)rounded(paint,base.rect(),source,0);
    }
    if(style==1||style==2||style==4){
        int value=style==4?c.n("bg_pixel_size"):c.n(style==1?"bg_blur_radius":"bg_glass_blur_radius");
        if(value>1){
            auto small=base.scaled(std::max(2,size.width()/value),std::max(2,size.height()/value),
                Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            base=small.scaled(size,Qt::IgnoreAspectRatio,style==4?Qt::FastTransformation:Qt::SmoothTransformation);
        }
    }
    const auto amplitude=c.real("bg_waves_amplitude"),freq=c.real("bg_waves_frequency");
    const int noise=c.n("bg_tv_noise_intensity")*115/100;
    const auto contrast=c.real("filter_contrast_factor");
    const auto levels=c.n("filter_posterize_levels")-1;
    const auto dark=c.color("filter_colorize_black"),light=c.color("filter_colorize_white");
    auto byte=[](int value){return std::clamp(value,0,255);};
    if(style==2||style==3||style==7||filter){
        auto input=base;
        const int glass=c.n("bg_glass_opacity");
        for(int y=0;y<size.height();++y){
            auto row=reinterpret_cast<QRgb*>(base.scanLine(y));
            auto original=reinterpret_cast<const QRgb*>(input.constScanLine(y));
            auto above=reinterpret_cast<const QRgb*>(input.constScanLine(std::max(0,y-1)));
            auto shift=style==7?int(std::sin(y*freq)*amplitude):0;
            for(int x=0;x<size.width();++x){
                int dx=style==2?int(rng()%13)-6:shift;
                auto pix=original[std::clamp(x+dx,0,size.width()-1)];
                int r=qRed(pix),g=qGreen(pix),b=qBlue(pix);
                if(style==3||style==2){
                    int delta=style==3?(int(rng()%(2*noise+1))-noise-(y%4==0?noise/3:0)):glass/6+int(rng()%17)-8;
                    r=byte(r+delta);g=byte(g+delta);b=byte(b+delta);
                }
                int l=(299*r+587*g+114*b)/1000;
                switch(filter){
                case 1:r=g=b=l;break;
                case 2:{
                    int a=r,h=g;
                    r=(393*a+769*h+189*b)/1000;g=(349*a+686*h+168*b)/1000;b=(272*a+534*h+131*b)/1000;
                }break;
                case 3:r=255-r;g=255-g;b=255-b;break;
                case 4:for(auto v:{&r,&g,&b})*v=((*v*levels+127)/255)*255/levels;break;
                case 5:
                    r=dark.red()+(light.red()-dark.red())*l/255;
                    g=dark.green()+(light.green()-dark.green())*l/255;
                    b=dark.blue()+(light.blue()-dark.blue())*l/255;break;
                case 6:for(auto v:{&r,&g,&b})*v=int((*v-128)*contrast)+128;break;
                case 7:r=g=b=128+l-qGray(above[std::max(0,x-1)]);break;
                }
                row[x]=qRgb(byte(r),byte(g),byte(b));
            }
        }
    }
    QPainter shade(&base);
    shade.fillRect(base.rect(),QColor(0,0,0,c.n("bg_dimming")*255/100));
    return base;
}
S escape(const QString &raw){
    auto value=raw.toHtmlEscaped();
    value.replace(QChar('\n'),q("<br>"));
    return str(value);
}
S markup(const Part &item,const Config &c,QTextDocument &doc,int px){
    auto text=q(item.text);
    using E=EntityType;
    auto spans=item.entities;
    if(!c.n("render_markdown")){
        std::erase_if(spans,[](auto &span){return span.type!=E::CustomEmoji && span.type!=E::Spoiler;});
    }else if(spans.empty()){
        // Format the source, then escape text runs. Raw user HTML is never passed to Qt.
        struct Tag { const char *tag; E type; };
        for(auto tag:{Tag{"\x60\x60\x60",E::Pre},Tag{"**",E::Bold},Tag{"__",E::Italic},Tag{"~~",E::StrikeOut},
            Tag{"||",E::Spoiler},Tag{"\x60",E::Code}}){
            const auto delim=q(tag.tag);
            int start=0;
            while(spans.size()<180){
                const int a=int(text.indexOf(delim,start));
                if(a<0)break;
                const int b=int(text.indexOf(delim,a+delim.size()));
                if(b<0)break;
                auto n=int(delim.size());
                for(auto &span:spans){
                    auto rebase=[&](int i){return i-(i>a?n:0)-(i>b?n:0);};
                    span.start=rebase(span.start);span.end=rebase(span.end);
                }
                text.remove(b,n);text.remove(a,n);
                spans.push_back({a,b-n,tag.type});
                start=b-n;
            }
        }
    }
    if(spans.size()>512)throw std::runtime_error("entity limit");
    std::set<int> stops={0,int(text.size())};
    for(auto &span:spans)if(span.start>=0&&span.end>span.start&&span.end<=text.size()){
        stops.insert(span.start);stops.insert(span.end);
    }
    int start=0;
    S html;
    for(int end:stops){
        if(!end)continue;
        S style;
        bool hidden=false;
        auto raw=text.mid(start,end-start);
        auto run=escape(raw);
        for(auto &span:spans)if(span.start<=start&&span.end>=end){
            switch(span.type){
            case E::Bold:case E::Semibold:style+="font-weight:700;";break;
            case E::Italic:style+="font-style:italic;";break;
            case E::Underline:style+="text-decoration:underline;";break;
            case E::StrikeOut:style+="text-decoration:line-through;";break;
            case E::Pre:case E::Code:style+="font-family:Consolas;background-color:"+c["code_bg_color"]+";";break;
            case E::Blockquote:run="<span style='color:"+c["quote_stripe_color"]+"'>▎</span>"+run;break;
            case E::Spoiler:hidden=true;break;
            case E::Url:case E::CustomUrl:case E::Email:case E::Mention:case E::MentionName:
                style+="color:"+c["link_color_hex"]+";";break;
            case E::CustomEmoji:{
                style+="font-size:"+std::to_string(px*c.n("emoji_size_percent")/100)+"px;";
                if(!span.emoji.isNull()&&c.n("render_tg_emoji")){
                    auto name="wbemoji:"+std::to_string(start);
                    doc.addResource(QTextDocument::ImageResource,QUrl(q(name)),QVariant(span.emoji));
                    auto size=std::to_string(px*c.n("emoji_visual_percent")/100);
                    auto align=c.n("emoji_y_offset")<0?"top":c.n("emoji_y_offset")>0?"bottom":"middle";
                    run="<img src='"+name+"' width='"+size+"' height='"+size+"' style='vertical-align:"+align+"'>";
                }
            }break;
            default:break;
            }
        }
        if(hidden){
            auto level=40+c.n("spoiler_opacity")*195/100;
            style="color:rgb("+std::to_string(level)+","+std::to_string(level)+","+std::to_string(level)+");";
            run=escape(QString(std::min<int>(32,int(raw.size())),QChar(0x2592)));
        }
        html+="<span style='"+style+"'>"+run+"</span>";
        start=end;
    }
    return html;
}
QFont font(const Config &c,int px){
    auto result=QApplication::font();
    auto family=q(c["font_family"]);
    const auto path=local(c["custom_font_path"]);
    static std::map<fs::path,int> fonts;
    int loaded=-1;
    if(!path.empty()){
        if(auto i=fonts.find(path);i!=fonts.end())loaded=i->second;
        else if(fonts.size()<32){
            loaded=QFontDatabase::addApplicationFont(QString::fromStdWString(path.wstring()));
            if(loaded>=0)fonts.emplace(path,loaded);
        }
    }
    if(loaded>=0){
        auto families=QFontDatabase::applicationFontFamilies(loaded);
        if(!families.empty())family=families.front();
    }
    result.setFamily(family);
    result.setPixelSize(px);
    result.setBold(c.n("font_bold"));
    result.setItalic(c.n("font_italic"));
    return result;
}
struct Layout {
    std::unique_ptr<QTextDocument> body;
    QString name;
    int x=0,y=0,w=0,h=0,bodyH=0,mediaW=0,mediaH=0,mediaCount=0,nameH=0;
};
QImage render(const Source &src,const Config &c,S &error){
    error.clear();
    auto customAvatar=src.forceAvatar||c.n("avatar_use_custom");
    auto customBg=src.forceBackground||c.n("bg_use_custom");
    auto bg=customBg?readImage(local(c["bg_custom_path"])):QImage();
    auto avatar=customAvatar?readImage(local(c["avatar_custom_path"])):QImage();
    if(customAvatar&&avatar.isNull()){error="Выберите аватар на вкладке «Аватар».";return {};}
    if(customBg&&bg.isNull()){error="Выберите изображение на вкладке «Фон».";return {};}
    if(src.parts.empty()){error="Сообщение недоступно для копирования.";return {};}
    const auto style=c.n("quote_style");
    const bool vertical=style==2,cloud=style==3;
    int face=(c.n("show_avatar")||src.forceAvatar)?c.n(cloud?"cloud_avatar_size":"avatar_size"):0;
    const int gap=face?(cloud?26:50):0;
    const int inset=cloud?38:0;
    const int width=1200,pad=50;
    int height=pad;
    int align=vertical?c.n("vertical_text_align"):0;
    const auto alignName=align==0?Qt::AlignLeft:align==1?Qt::AlignHCenter:Qt::AlignRight;
    const S alignText=align==0?"left":align==1?"center":"right";
    auto nameFont=font(c,c.n(cloud?"cloud_author_font_size":"author_font_size"));
    nameFont.setBold(cloud||c.n("font_bold"));
    QFontMetrics names(nameFont);
    std::vector<Layout> boxes;
    for(auto &item:src.parts){
        auto &box=boxes.emplace_back();
        box.y=height;
        box.x=pad+inset+((style==0||cloud)?face+gap:0);
        box.w=width-2*(pad+inset)-(vertical?0:face+gap);
        auto name=c.n("ignore_last_name")&&!item.firstName.empty()?item.firstName:item.name;
        if(name.empty())name=c["unknown_author_label"];
        box.name=q(c[cloud?"cloud_author_prefix":"author_prefix"]+name);
        int reserve=c.n("show_name_emoji")&&!item.status.isNull()?names.height()+8:0;
        box.name=names.elidedText(box.name,Qt::ElideRight,box.w-reserve);
        box.nameH=names.height()+16;
        const bool media=c.n("quote_render_image")&&(!item.link||c.n("quote_link_preview"));
        if(media&&!item.media.empty()){
            box.mediaCount=c.n("quote_multiple_media")?int(item.media.size()):1;
            box.mediaW=box.w*c.n("quote_image_size_horizontal")/100;
            auto size=item.media.front().size().scaled(box.mediaW,620,Qt::KeepAspectRatio);
            box.mediaH=std::max(40,(box.mediaCount==1?size.height():std::min(730,box.mediaW))*c.n("quote_image_size_vertical")/100);
        }
        const int px=std::max(12,c.n(cloud?"cloud_quote_font_size":"quote_font_size")*(box.mediaCount?100-c.n("quote_text_reduction"):100)/100);
        box.body=std::make_unique<QTextDocument>();
        box.body->setDefaultFont(font(c,px));
        box.body->setTextWidth(box.w);
        S html="<div style='color:"+c["text_color_hex"]+";text-align:"+alignText+";line-height:"+std::to_string(125+100*c.n("line_spacing")/px)+"%;'>";
        bool hasText=!item.text.empty();
        if(hasText)html+=markup(item,c,*box.body,px);
        if(media&&item.hasAttachment){
            auto title=q(item.mediaTitle);
            if(!item.fileName.empty()){
                auto file=q(item.fileName);
                int pos=int(file.lastIndexOf(QChar('.')));
                title=q(c["attach_label_file"]);
                title.replace(q("{name}"),pos>0?file.left(pos):file);
                title.replace(q("{ext}"),pos>0?file.mid(pos+1):QString());
                title.replace(q("{size}"),q(item.fileSize));
            }
            if(!title.isEmpty()){
                html+=(hasText?S("<br>"):S{})+"<b>"+escape(title)+"</b>";
                if(!item.description.empty())html+="<br><span style='font-size:82%;'>"+escape(q(item.description))+"</span>";
                hasText=true;
            }
            if(c.n("enable_transcription")&&!item.transcript.empty()){
                html+="<p style='margin-left:"+std::to_string(c.n("trans_offset_x"))+"px;margin-top:"+std::to_string(c.n("trans_offset_y"))+"px;'><i>"+escape(q(item.transcript))+"</i></p>";
                hasText=true;
            }
        }
        if(!hasText&&!box.mediaCount)html+=escape(q(c["attach_label_none"]));
        box.body->setHtml(q(html+"</div>"));
        box.bodyH=int(std::ceil(box.body->size().height()))+4;
        const int content=box.bodyH+box.nameH+(box.mediaCount?box.mediaH+18:0)+2*inset;
        box.h=vertical?content+face+gap:std::max(face,content);
        height+=box.h+36;
        if(height>8100){error="Цитата слишком высокая. Уменьшите шрифт или выберите меньше сообщений.";return {};}
    }
    const int blockHeight=height-36+pad;
    height=std::max(600,blockHeight);
    auto first=customAvatar?avatar:src.parts.front().avatar;
    auto image=background(c,customBg?bg:first,QSize(width,height),src.seed,customBg);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setFont(nameFont);
    for(size_t i=0;i<boxes.size();++i){
        auto &box=boxes[i];auto &item=src.parts[i];
        const int top=box.y+(height-blockHeight)/2;
        if(face){
            int x=vertical?(width-face)/2:style==1?width-pad-face:pad;
            int y=vertical?top:cloud?top+box.h-face:top+(box.h-face)/2;
            auto pic=customAvatar?avatar:item.avatar;
            QRect rc(x,y,face,face);
            if(!pic.isNull())rounded(p,rc,pic,c.n("avatar_rounding"));
            else{
                p.save();p.setPen(Qt::NoPen);
                p.setBrush(QColor::fromHsv(int((i*87+src.seed)%360),130,198));
                p.drawRoundedRect(rc,face*c.n("avatar_rounding")/200.,face*c.n("avatar_rounding")/200.);
                p.setPen(Qt::white);p.setFont(font(c,face/3));
                p.drawText(rc,Qt::AlignCenter,q(item.name).left(1).toUpper());p.restore();
            }
        }
        int x=box.x;
        int y=vertical?top+face+gap:top+(box.h-box.bodyH-box.nameH-(box.mediaCount?box.mediaH+18:0))/2;
        if(cloud){
            auto color=c.color("cloud_bubble_color");color.setAlpha(c.n("cloud_bubble_opacity")*255/100);
            p.setPen(Qt::NoPen);p.setBrush(color);
            p.drawRoundedRect(QRect(x-inset,top,box.w+2*inset,box.h),36,36);
        }
        auto drawAuthor=[&]{
            static const char *colors[]={"#FF827E","#FFB460","#BB95FF","#6DE6A0","#60DAD9","#73BEFF","#FE92CB"};
            p.setPen(cloud&&c.n("use_profile_color")?QColor::fromString(q(colors[item.color%7])):c.color("author_color_hex"));
            p.drawText(QRect(x,y,box.w,box.nameH),alignName|Qt::AlignVCenter,box.name);
            if(c.n("show_name_emoji")&&!item.status.isNull()){
                auto h=names.height();
                auto pos=x+names.horizontalAdvance(box.name)+6;
                rounded(p,QRect(std::min(pos,x+box.w-h),y+8,h,h),item.status,0,false);
            }
            y+=box.nameH;
        };
        if(cloud)drawAuthor();
        if(box.mediaCount){
            int cols=box.mediaCount==1?1:box.mediaCount<=4?2:3;
            int rows=(box.mediaCount+cols-1)/cols;
            int rh=box.mediaH/rows;
            for(int j=0;j<box.mediaCount;++j){
                int per=std::min(cols,box.mediaCount-(j/cols)*cols);
                int cw=box.mediaW/per;
                QRect rect(x+(box.w-box.mediaW)/2+cw*(j%cols),y+rh*(j/cols),cw-4,rh-4);
                rounded(p,rect,item.media[j],c.n("quote_image_radius"),box.mediaCount!=1);
            }
            y+=box.mediaH+18;
        }
        p.save();
        p.translate(x+c.n("text_offset_x"),y+c.n("text_offset_y"));
        QAbstractTextDocumentLayout::PaintContext context;
        box.body->documentLayout()->draw(&p,context);
        p.restore();
        y+=box.bodyH;
        if(!cloud)drawAuthor();
    }
    return image;
}
} // namespace Quote
