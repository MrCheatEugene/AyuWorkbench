// Compiled only for the isolated, logged-out smoke test. Never distributed.
extern "C" int wbProbe(){
    std::ofstream out("ui-probe.txt");
    out<<"starting"<<std::endl;
    QWidget parent;
    const auto &style=**static_cast<const style::InputField**>(wbImports[ProbeStyle]);
    Field editor(&parent,style,Field::Mode::MultiLine);
    parent.resize(640,480);
    parent.show();
    out<<"field "<<isType(&editor,ComposeField)<<std::endl;
    Chat chat(nullptr);
    chat.attach(&editor);
    auto submit=[&](S draft,Qt::Key key){
        editor.setText(q(draft));
        QKeyEvent shortcut(QEvent::ShortcutOverride,key,Qt::NoModifier);
        QCoreApplication::sendEvent(chat.input.data(),&shortcut);
        QKeyEvent e(QEvent::KeyPress,key,Qt::NoModifier);
        QCoreApplication::sendEvent(chat.input.data(),&e);
        const auto started=GetTickCount64();
        while(chat.pending && GetTickCount64()-started<12000){
            QCoreApplication::processEvents();
            Sleep(10);
        }
        return str(editor.getLastText());
    };
    auto check=[&](S draft,Qt::Key key){
        out<<submit(std::move(draft),key)<<std::endl;
    };
    check(".calc (25+15)*3",Qt::Key_Return);
    check(".ts 1735689600",Qt::Key_Tab);
    check("2^3+1",Qt::Key_Tab);
    check(".shrift Привет",Qt::Key_Return);
    check(".plain **Telegram**",Qt::Key_Return);
    chat.show("Reading view");
    out<<"card "<<(chat.card->toPlainText()==q("Reading view"))<<std::endl;
    auto palette=renderImage({{"image","palette"},{"colors",J::array({"#232456","#81F3E2"})}});
    auto gold=renderImage({{"image","gold"},{"items",J::array({{{"author","Анна"},{"text","Привет! Это проверка золотой рамки TikTok с достаточно длинным текстом для переноса на несколько строк."},{"date",1735689600LL}},{{"author","Борис"},{"text","Второй комментарий."},{"date",1735689660LL}}})}});
    gold.save("M:/ayu/AyuWorkbench/build/gold-test.png","PNG");
    out<<"images "<<palette.width()<<" "<<gold.width()<<std::endl;
    check(".calc 76876+888",Qt::Key_Return);
    check(".calc 100*3 =",Qt::Key_Equal);
    check(".cr 10 USD RUB",Qt::Key_Return);
    const auto typo=submit(".cr 10 USD RBU",Qt::Key_Return);
    out<<"invalid "<<(typo==".cr 10 USD RBU" && chat.card && chat.card->isVisible())<<std::endl;
    const auto badAmount=submit(".cr ten USD RUB",Qt::Key_Return);
    out<<"bad amount "<<(badAmount==".cr ten USD RUB" && chat.card && chat.card->isVisible())<<std::endl;
    const auto badBase=submit(".cr 10 ZZZ RUB",Qt::Key_Return);
    out<<"bad base "<<(badBase==".cr 10 ZZZ RUB" && chat.card
        && chat.card->toPlainText().contains(q("Черновик сохранён")))<<std::endl;
    const auto styled=submit(".nya Спасибо",Qt::Key_Return);
    out<<"nya "<<(q(styled).contains(q("Спасибки")))<<std::endl;
    const auto edited=submit(".vignette 120",Qt::Key_Return);
    out<<"vignette "<<(edited.empty() && chat.strength==120)<<std::endl;
    check(".ccr btc",Qt::Key_Return);
    auto quote=call(*tool("quote"),{{"mode","command"},{"command",".fq"},{"body","Hello | Alice"}});
    if(get(quote,"image")!="quote"||quote.at("items").at(0).at("author")!="Alice")return 0;
    Quote::Config config;
    auto sample=Quote::example();
    S error;
    auto &part=sample.parts.front();
    part.avatar=palette.scaled(400,400);
    part.name="Анна Миронова";
    for(int i=0;i<8;i++){
        config.data["quote_style"]=std::to_string(i%4);
        config.data["bg_style"]=std::to_string(i);
        config.data["bg_filter"]=std::to_string(i);
        if(i==4){part.media={gold,palette,part.avatar};part.hasAttachment=true;}
        auto image=Quote::render(sample,config,error);
        if(image.isNull()||image.width()!=1200||image.height()<600)return 0;
        if(!image.save(q("quote-test-"+std::to_string(i)+".png"),"PNG"))return 0;
        if(!i){
            auto png=Quote::encoded(image,false);
            auto webp=Quote::encoded(Quote::makeSticker(image),true);
            if(webp.isEmpty()||png.isEmpty())return 0;
            std::ofstream("quote-test-0.webp",std::ios::binary).write(&webp[0],webp.size());
        }
    }
    config.save(L"quote-test-config.qtfp",true);
    Quote::Config roundtrip;
    roundtrip.load(L"quote-test-config.qtfp",true);
    if(roundtrip.data!=config.data)return 0;
    auto *ui=new Quote::Editor(&parent,nullptr,Quote::example(),false,false);
    ui->start(0);
    QCoreApplication::processEvents();
    if(!ui->ready()||!ui->window()->grab().toImage().save(q("quote-test-ui.png"),"PNG"))return 0;
    ui->window()->close();
    out<<"quotify 8 4 1"<<std::endl;
    out<<"done"<<std::endl;
    return 1;
}
