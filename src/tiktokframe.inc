// TikTok-comment card inside the exact gilded frame from the original
// tiktokframe.plugin (clipartmax golden frame, interior cut out by flood fill).
const QImage &tiktokFrame(){
    static const QImage frame=[]{
        HMODULE module=nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&tiktokFrame),&module);
        if(!module)return QImage();
        HRSRC resource=FindResourceW(module,L"TIKTOKFRAME",MAKEINTRESOURCEW(10));
        auto data=resource?static_cast<const unsigned char*>(LockResource(LoadResource(module,resource))):nullptr;
        auto size=resource?SizeofResource(module,resource):0;
        if(!data||!size)return QImage();
        return QImage::fromData(data,int(size),"PNG").convertToFormat(QImage::Format_ARGB32_Premultiplied);
    }();
    return frame;
}
constexpr int TikTokFrameW=1154,TikTokFrameH=774;
constexpr int TikTokInnerLeft=185,TikTokInnerTop=178,TikTokInnerRight=973,TikTokInnerBottom=595;

QImage letterAvatar(const QString &name,int size){
    static const QColor colors[]={QColor(255,99,71),QColor(60,179,113),QColor(65,105,225),QColor(238,130,238),QColor(255,165,0)};
    int sum=0;
    for(auto ch:name)sum+=ch.unicode();
    const auto trimmed=name.trimmed();
    QImage image(size,size,QImage::Format_ARGB32_Premultiplied);
    image.fill(colors[trimmed.isEmpty()?0:sum%5]);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    QFont font=QApplication::font();
    font.setPixelSize(std::max(1,int(size*.45)));
    font.setBold(true);
    p.setFont(font);
    p.setPen(Qt::white);
    p.drawText(image.rect(),Qt::AlignCenter,trimmed.isEmpty()?QString("?"):trimmed.left(1).toUpper());
    return image;
}
QImage roundAvatar(const QImage &source,int size){
    QImage out(size,size,QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath path;
    path.addEllipse(QRectF(0,0,size,size));
    p.setClipPath(path);
    if(!source.isNull()){
        const int side=std::min(source.width(),source.height());
        QRect crop((source.width()-side)/2,(source.height()-side)/2,side,side);
        p.drawImage(QRect(0,0,size,size),source,crop);
    }
    return out;
}
QImage renderTikTokFrame(const J &r,History *history){
    const auto &frame=tiktokFrame();
    if(frame.isNull())return {};
    const auto &records=r.at("items");
    if(records.empty()||records.size()>4)return {};
    const int pad=40,avatarSize=110,gap=30,minCard=620,maxCard=1400,colWidth=760,lineSpacing=12;
    QFont nameFont=QApplication::font();nameFont.setPixelSize(30);nameFont.setBold(true);
    QFont bodyFont=QApplication::font();bodyFont.setPixelSize(38);bodyFont.setBold(true);
    QFont timeFont=QApplication::font();timeFont.setPixelSize(22);
    QFontMetrics nameMetrics(nameFont),bodyMetrics(bodyFont),timeMetrics(timeFont);
    struct Block{
        QImage image;
        int height=0,width=0,y=0;
        QImage avatar;
    };
    std::vector<Block> blocks;
    int maxWidth=minCard;
    for(auto &row:records){
        auto name=q(get(row,"author")).trimmed();
        if(name.isEmpty())name=q("Пользователь");
        const auto text=q(get(row,"text"));
        const auto date=row.value("date",qint64(0));
        const qint64 uid=row.value("uid",qint64(0));
        const auto timeText=date>0?QDateTime::fromSecsSinceEpoch(date).toString("HH:mm"):QString();
        const auto nameLine=nameMetrics.elidedText(name,Qt::ElideRight,colWidth);
        const int nameW=nameMetrics.horizontalAdvance(nameLine);
        const int nameH=std::max(32,nameMetrics.height());
        int maxLine=0,paragraphStart=0;
        for(int i=0;i<=text.size();++i){
            if(i==text.size()||text[i]==QChar('\n')){
                maxLine=std::max(maxLine,bodyMetrics.horizontalAdvance(text.mid(paragraphStart,i-paragraphStart)));
                paragraphStart=i+1;
            }
        }
        const int textW=std::min(colWidth,maxLine);
        QTextDocument doc;
        doc.setDocumentMargin(0);
        doc.setDefaultFont(bodyFont);
        QTextBlockFormat format;
        const int fontHeight=std::max(1,bodyMetrics.height());
        format.setLineHeight(int(std::lround(100.0*(fontHeight+lineSpacing)/fontHeight)),QTextBlockFormat::ProportionalHeight);
        QTextCharFormat charFormat;
        charFormat.setForeground(QColor(20,20,20));
        QTextCursor cursor(&doc);
        cursor.setBlockFormat(format);
        cursor.insertText(text,charFormat);
        doc.setTextWidth(colWidth);
        const int textH=int(std::ceil(doc.size().height()));
        const int timeReserved=timeText.isEmpty()?0:34;
        const int blockH=std::max(avatarSize,nameH+16+textH+timeReserved)+pad/2;
        const int blockW=std::clamp(pad+avatarSize+gap+std::max({textW,nameW,200})+pad,minCard,maxCard);
        maxWidth=std::max(maxWidth,std::min(blockW,maxCard));
        Block block;
        block.height=blockH;block.width=blockW;
        block.image=QImage(blockW,blockH,QImage::Format_RGB32);
        block.image.fill(Qt::white);
        QPainter p(&block.image);
        p.setRenderHint(QPainter::Antialiasing);
        const int textX=pad+avatarSize+gap;
        p.setFont(nameFont);
        p.setPen(QColor(120,120,120));
        p.drawText(QPointF(textX,nameMetrics.ascent()),nameLine);
        p.save();
        p.translate(textX,nameH+16);
        QAbstractTextDocumentLayout::PaintContext context;
        doc.documentLayout()->draw(&p,context);
        p.restore();
        if(!timeText.isEmpty()){
            const int timeW=timeMetrics.horizontalAdvance(timeText);
            const int timeX=blockW-pad-timeW;
            const int timeY=blockH-timeReserved/2-timeMetrics.height()/2;
            p.setFont(timeFont);
            p.setPen(QColor(170,170,170));
            p.drawText(QPointF(timeX,timeY+timeMetrics.ascent()),timeText);
        }
        p.end();
        QImage picture;
        if(history&&uid>0){
            auto &data=history->session().data();
            if(auto peer=data.userLoaded(UserId(uint64(uid)))){
                Ui::PeerUserpicView view;
                picture=PeerData::GenerateUserpicImage(peer,view,256,0);
            }
        }
        block.avatar=picture.isNull()?roundAvatar(letterAvatar(name,avatarSize*2),avatarSize):roundAvatar(picture,avatarSize);
        blocks.push_back(std::move(block));
    }
    const int count=int(blocks.size());
    int y=pad;
    for(auto &b:blocks){b.y=y;y+=b.height+pad;}
    const int cardW=count==1?blocks.front().width:std::max(minCard,std::min(maxWidth,maxCard));
    const int cardH=y;
    QImage card(cardW,cardH,QImage::Format_RGB32);
    card.fill(Qt::white);
    {
        QPainter p(&card);
        p.setRenderHint(QPainter::Antialiasing);
        if(count>1){
            p.setPen(QPen(QColor(225,225,225),4));
            const int threadX=pad+avatarSize/2;
            p.drawLine(threadX,pad+avatarSize/2,threadX,blocks.back().y+avatarSize/2);
        }
        for(auto &b:blocks)p.drawImage(0,b.y,b.image);
    }
    int padLeft=0,padTop=0;
    const int innerW=TikTokInnerRight-TikTokInnerLeft,innerH=TikTokInnerBottom-TikTokInnerTop;
    const double target=double(innerW)/double(innerH),distortion=1.35;
    const double ratio=double(cardW)/double(cardH);
    QImage padded=card;
    if(ratio>target*distortion){
        const int extra=std::max(0,int(cardW/(target*distortion))-cardH);
        padTop=extra/2;
        QImage wider(cardW,cardH+extra,QImage::Format_RGB32);wider.fill(Qt::white);
        QPainter p(&wider);p.drawImage(0,padTop,card);p.end();padded=wider;
    }else if(ratio<target/distortion){
        const int extra=std::max(0,int(cardH*target/distortion)-cardW);
        padLeft=extra/2;
        QImage wider(cardW+extra,cardH,QImage::Format_RGB32);wider.fill(Qt::white);
        QPainter p(&wider);p.drawImage(padLeft,0,card);p.end();padded=wider;
    }
    const double sx=double(innerW)/padded.width(),sy=double(innerH)/padded.height();
    const auto stretched=padded.scaled(innerW,innerH,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
    QImage canvas(TikTokFrameW,TikTokFrameH,QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::black);
    {
        QPainter p(&canvas);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(TikTokInnerLeft,TikTokInnerTop,stretched);
        const double average=(sx+sy)/2;
        for(auto &b:blocks){
            const int screenSize=std::max(1,int(avatarSize*average));
            const int screenX=TikTokInnerLeft+int(pad*sx);
            const int screenY=TikTokInnerTop+int((b.y+padTop)*sy);
            auto avatar=b.avatar;
            if(avatar.width()!=screenSize)avatar=avatar.scaled(screenSize,screenSize,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            p.drawImage(screenX,screenY,avatar);
        }
        p.drawImage(0,0,frame);
    }
    return canvas;
}
