namespace Quote {
fs::path pick(const wchar_t *types,const wchar_t *ext=nullptr,const wchar_t *name=nullptr){
    wchar_t file[32768]={};
    if(name)wcscpy_s(file,name);
    OPENFILENAMEW dialog{sizeof(OPENFILENAMEW)};
    dialog.hwndOwner=GetActiveWindow();
    dialog.lpstrFilter=types;
    dialog.lpstrDefExt=ext;
    dialog.lpstrFile=file;dialog.nMaxFile=DWORD(std::size(file));
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(name?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(name?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return {};
    return local(str(QString::fromWCharArray(file)));
}
S chooseColor(const QColor &color){
    static COLORREF custom[16]={};
    CHOOSECOLORW dialog{sizeof(CHOOSECOLORW)};
    dialog.hwndOwner=GetActiveWindow();
    dialog.rgbResult=RGB(color.red(),color.green(),color.blue());
    dialog.lpCustColors=custom;
    dialog.Flags=CC_RGBINIT | CC_FULLOPEN;
    if(!ChooseColorW(&dialog))return {};
    char result[8];
    std::snprintf(result,sizeof(result),"#%02X%02X%02X",GetRValue(dialog.rgbResult),GetGValue(dialog.rgbResult),GetBValue(dialog.rgbResult));
    return result;
}
QImage makeSticker(const QImage &frame){
    auto small=frame.scaled(512,512,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    QImage webp(small.size(),Format);
    webp.fill(Qt::transparent);
    {QPainter p(&webp);p.setRenderHint(QPainter::Antialiasing);rounded(p,webp.rect(),small,10);}
    return webp;
}
QByteArray encoded(const QImage &image,bool sticker){
    for(int quality:{96,85,70}){
        QByteArray bytes;
        QBuffer buffer(&bytes);
        if(!buffer.open(QIODevice::WriteOnly))return {};
        if(!image.save(&buffer,sticker?"WEBP":"PNG",sticker?quality:-1))return {};
        buffer.close();
        if(!sticker||bytes.size()<512*1024)return bytes;
    }
    return {};
}
fs::path output(const QImage &frame,const Config &c){
    auto dir=local(c["export_path"]);
    if(dir.empty())dir=folder()/L"gallery";
    fs::create_directories(dir);
    auto path=dir/(L"Quotify-"+std::to_wstring(std::time(nullptr))+L"-"+std::to_wstring(GetTickCount64())+L".png");
    if(!frame.save(QString::fromStdWString(path.wstring()),"PNG"))return {};
    return path;
}
Source example(){
    Source source;
    Part part;
    part.text="Лучше один раз увидеть, как выглядит **цитата**, чем читать описание её настроек.";
    part.name="Quotify+";
    part.color=4;
    source.parts.push_back(std::move(part));
    return source;
}
class Editor;
QPointer<Editor> editor;
class Editor final:public QObject {
    QPointer<Chat> chat;
    History *history=nullptr;
    QPointer<QWidget> panel;
    QWidget *preview=nullptr;
    QPushButton *heading=nullptr,*status=nullptr,*captionLabel=nullptr;
    QTextEdit *comment=nullptr;
    Source source;
    Config prefs;
    QImage frame;
    S error;
    QString initial;
    int page=0,reloadTimer=0,attempt=0;
    bool waitingVoice=false;
    J recipe;
    bool settingsOnly=false,commandMode=false;
    std::map<QObject*,std::function<void()>> clicks;
    std::vector<QWidget*> rows;
    std::map<QTextEdit*,const Option*> fields;
    std::vector<QPushButton*> tabs;
    QObject *pressed=nullptr;
    static constexpr int W=924,H=629,Left=550;
public:
    explicit Editor(QWidget *host,Chat *origin,Source input,bool only,bool command,J request={}):
        QObject(nullptr),chat(origin),history(origin?origin->history():nullptr),
        source(std::move(input)),prefs(config()),settingsOnly(only),commandMode(command),recipe(std::move(request)){
        panel=new QWidget(host,Qt::Dialog);
        setParent(panel);
        panel->setAttribute(Qt::WA_DeleteOnClose);
        panel->setWindowTitle(q("Quotify+"));
        panel->setWindowModality(Qt::WindowModal);
        panel->setFixedSize(W,H);
        panel->setStyleSheet(q(
            "QWidget{background:#121c27;color:#edf4fc;font:14px 'Segoe UI';}"
            "QPushButton{padding:3px 6px;border:0;border-radius:7px;background:#213448;}"
            "QPushButton:hover{background:#304c68;}QPushButton:pressed{background:#177ca6;}"
            "QTextEdit{border:1px solid #2e465d;border-radius:6px;padding:2px 6px;background:#101923;}"
            "QTextEdit:focus{border-color:#52bae7;}"));
        panel->installEventFilter(this);
        if(chat&&chat->field)initial=chat->field->getLastText();
        auto title=label("Quotify+",18,12,174,38);
        title->setStyleSheet(q("font:600 23px 'Segoe UI';text-align:left;background:transparent;color:#9be0ff;"));
        if(std::any_of(source.parts.begin(),source.parts.end(),[](auto &p){return bool(p.voice);})){
            button("Расшифровать",190,15,128,32,[this]{transcribe();});
        }else button("Новый фон",204,15,113,32,[this]{source.seed=uint32_t(GetTickCount64());refresh();});
        button("Статистика",325,15,111,32,[this]{statistics();});
        button("Закрыть",444,15,88,32,[this]{panel->close();});
        preview=new QWidget(panel);
        preview->setGeometry(18,59,514,368);
        preview->installEventFilter(this);
        comment=new QTextEdit(panel);
        comment->setAcceptRichText(false);
        captionLabel=label("Подпись",18,449,80,30);
        comment->setGeometry(100,439,432,58);
        comment->installEventFilter(this);
        if(!settingsOnly){
            const S names[]={"Фото","Файл PNG","Стикер","Копировать","Сохранить"};
            for(int i=0;i<5;++i){
                auto btn=button(names[i],18+(i%3)*174,509+(i/3)*40,166,34,[this,i]{finish(i+1);});
                if(i==0)btn->setStyleSheet(q("background:#1686ba;font-weight:600;"));
            }
        }
        status=label("",18,settingsOnly?509:591,514,30);
        status->setStyleSheet(q("font:13px 'Segoe UI';color:#97b7d0;background:transparent;text-align:left;"));
        for(int i=0;i<int(pages.size());++i){
            tabs.push_back(button(pages[i],Left+(i%4)*90,15+(i/4)*34,86,30,[this,i]{if(collect()){page=i;rebuild();refresh();}}));
        }
        heading=label("",Left,121,356,28);
        heading->setStyleSheet(q("font:600 15px 'Segoe UI';text-align:left;background:transparent;color:#81d0fa;"));
        button("Применить",Left,503,170,34,[this]{if(collect()){refresh();commit();}});
        button("Сохранить стиль",Left+178,503,178,34,[this]{save();});
        button("Импорт",Left,545,112,32,[this]{importConfig();});
        button("Экспорт",Left+119,545,112,32,[this]{exportConfig();});
        button("Сбросить",Left+238,545,118,32,[this]{prefs=Config();rebuild();refresh();commit();});
        button("Сбросить статистику",Left,585,192,30,[this]{stats(true);statistics();});
        button("Папка экспорта",Left+200,585,156,30,[this]{
            auto path=local(prefs["export_path"]);
            if(path.empty())path=folder()/L"gallery";
            fs::create_directories(path);
            ShellExecuteW(GetActiveWindow(),L"open",path.c_str(),nullptr,nullptr,SW_SHOW);
        });
        rebuild();
        refresh();
    }
    void start(int action){
        if(editor&&editor!=this&&editor->panel)editor->panel->close();
        if(chat && !action && !recipe.empty()){
            for(auto &part:source.parts)if(part.loadedPhoto||part.loadedDocument){
                reloadTimer=startTimer(750);break;
            }
        }
        editor=this;
        if(!settingsOnly && action && !frame.isNull()){
            if(finish(action))return;
        }
        panel->show();panel->raise();
    }
    HistoryItem *valid(FullMsgId id){
        if(!chat||chat->history()!=history||!history||history->peer->id!=id.peer)return nullptr;
        auto item=history->session().data().message(id);
        return (item&&item->allowsForward())?item:nullptr;
    }
    void transcribe(){
        if(waitingVoice)return;
        for(auto &part:source.parts){
            if(!part.voice)continue;
            auto item=valid(part.voice);
            if(!item)continue;
            prefs.data["enable_transcription"]="1";
            auto &api=history->session().api().transcribes();
            auto &entry=api.entry(item);
            if(!entry.result.isEmpty()){part.transcript=str(entry.result.left(5000));refresh();continue;}
            if(!api.onDevice(item)&&!history->session().user()->isPremium()&&!api.freeFor(item)){
                status->setText(q("Расшифровка недоступна для этого аккаунта."));return;
            }
            if(!entry.pending&&!entry.requestId)api.toggle(item);
            waitingVoice=true;attempt=0;
            if(!reloadTimer)reloadTimer=startTimer(750);
            status->setText(q("Идёт расшифровка в AyuGram…"));
        }
    }
    void timerEvent(QTimerEvent *e) override {
        if(e->timerId()!=reloadTimer)return;
        auto stop=[&]{killTimer(reloadTimer);reloadTimer=0;waitingVoice=false;};
        try{
            if(!chat || chat->history()!=history || !panel->isVisible()){stop();return;}
            if(waitingVoice){
                bool waiting=false;
                for(auto &part:source.parts){
                    if(!part.voice)continue;
                    if(auto item=valid(part.voice)){
                        auto &entry=history->session().api().transcribes().entry(item);
                        if(entry.pending||entry.requestId)waiting=true;
                        else if(!entry.result.isEmpty())part.transcript=str(entry.result.left(5000));
                    }
                }
                if(waiting&&++attempt<120)return;
                stop();refresh();
                if(waiting||std::none_of(source.parts.begin(),source.parts.end(),[](auto &p){return !p.transcript.empty();}))
                    status->setText(q("AyuGram не вернул расшифровку."));
                return;
            }
            if(++attempt==1 || attempt==4){
                auto updated=capture(chat,recipe);
                if(!updated.parts.empty()){
                    updated.seed=source.seed;
                    source=std::move(updated);refresh();
                }
            }
            if(attempt>=4)stop();
        }catch(...){stop();}
    }
    void statistics(){
        auto counts=stats();
        S line="Всего "+std::to_string(counts.value("total",0))+"   ·   По сообщениям "+std::to_string(counts.value("normal",0))
            +"   ·   Свой текст "+std::to_string(counts.value("fake",0));
        status->setText(q(line));
        S details;
        for(auto &[key,value]:counts.items())if(key.starts_with("."))details+=key+"  "+value.dump()+"\n";
        status->setToolTip(q(details));
    }
    QWidget *window() const{return panel;}
    bool ready() const{return !frame.isNull();}
private:
    QPushButton *label(const S &text,int x,int y,int w,int h){
        auto b=new QPushButton(q(text),panel);
        b->setGeometry(x,y,w,h);
        b->setFocusPolicy(Qt::NoFocus);
        b->setStyleSheet(q("text-align:left;background:transparent;color:#c1d5e6;"));
        b->show();
        return b;
    }
    QPushButton *button(const S &text,int x,int y,int w,int h,std::function<void()> fn){
        auto b=new QPushButton(q(text),panel);
        b->setGeometry(x,y,w,h);b->installEventFilter(this);
        b->setCursor(Qt::PointingHandCursor);
        b->show();
        clicks.emplace(b,std::move(fn));
        return b;
    }
    bool collect(){
        for(auto &[field,option]:fields){
            auto text=str(field->toPlainText());
            if(!prefs.set(*option,text)){
                status->setText(q(S("Проверьте значение «")+option->label+"»"));
                field->setFocus();
                return false;
            }
        }
        return true;
    }
    void commit(){
        if(!settingsOnly)return;
        try{persist(prefs);status->setText(q("Сохранено"));}
        catch(...){status->setText(q("Не удалось сохранить настройки."));}
    }
    void save(){
        if(!collect())return;
        refresh();
        try{persist(prefs);status->setText(q("Настройки сохранены для следующих цитат"));}
        catch(...){status->setText(q("Не удалось сохранить настройки."));}
    }
    void importConfig(){
        auto path=pick(L"Quotify+ (*.qtfp, *.json)\0*.qtfp;*.json\0\0");
        if(path.empty())return;
        auto candidate=prefs;
        candidate.load(path,true);
        prefs=candidate;
        rebuild();refresh();
        status->setText(q("Импортирован стиль. Пути к локальным файлам сохранены."));
        commit();
    }
    void exportConfig(){
        if(!collect())return;
        auto path=pick(L"Quotify+ (*.qtfp)\0*.qtfp\0JSON (*.json)\0*.json\0\0",L"qtfp",L"Quotify.qtfp");
        if(path.empty())return;
        prefs.save(path,path.extension()!=L".json");
        status->setText(q("Настройки экспортированы"));
    }
    void change(const Option &o){
        if(!collect())return;
        auto value=prefs[o.key];
        if(o.kind==Toggle)value=prefs.n(o.key)?"0":"1";
        if(o.kind==Choice)value=std::to_string((prefs.n(o.key)+1)%o.choices.size());
        if(o.kind==Color){value=chooseColor(prefs.color(o.key));if(value.empty())return;}
        if(o.kind==ImageFile||o.kind==FontFile){
            auto path=pick(o.kind==FontFile?L"Шрифт (*.ttf, *.otf)\0*.ttf;*.otf\0\0":L"Изображение\0*.png;*.jpg;*.jpeg;*.webp;*.bmp\0\0");
            if(path.empty())return;
            value=pathText(path);
            if(o.kind==ImageFile){
                if(readImage(path).isNull()){status->setText(q("Не удалось открыть изображение"));return;}
                prefs.data[page==3?"avatar_use_custom":"bg_use_custom"]="1";
            }
        }
        if(!prefs.set(o,value))return;
        rebuild();refresh();commit();
    }
    void rebuild(){
        for(int i=0;i<int(tabs.size());++i)tabs[i]->setStyleSheet(q(
            i==page?"background:#235b78;color:#b5edff;font-weight:600;":"font:13px 'Segoe UI';"));
        fields.clear();
        for(auto w:rows){
            clicks.erase(w);w->hide();w->deleteLater();
        }
        rows.clear();
        heading->setText(q(pages[page]));
        int y=154;
        for(auto &o:options)if(o.page==page){
            auto title=label(o.label,Left,y,193,35);
            title->setStyleSheet(q("text-align:left;background:transparent;color:#c3d6e8;font:13px 'Segoe UI';"));
            rows.push_back(title);
            auto text=prefs[o.key];
            if(o.kind==String||o.kind==Number||o.kind==Command){
                auto field=new QTextEdit(panel);
                field->setAcceptRichText(false);field->setPlainText(q(text));field->setGeometry(Left+194,y,162,36);
                field->installEventFilter(this);
                if(o.kind==Number)field->setToolTip(q(std::to_string(int(o.lo))+" — "+std::to_string(int(o.hi))));
                fields[field]=&o;
                rows.push_back(field);
                field->show();
            }else{
                auto file=o.kind==ImageFile||o.kind==FontFile;
                if(o.kind==Choice)text=o.choices[prefs.n(o.key)];
                if(o.kind==Toggle)text=prefs.n(o.key)?"Вкл":"Выкл";
                if(file)text=text.empty()?"Выбрать…":"Заменить…";
                auto btn=button(text,Left+194,y,file?122:162,35,[this,option=&o]{change(*option);});
                if(o.kind==Toggle&&prefs.n(o.key))btn->setStyleSheet(q("color:#a1f0d7;background:#1a493e;"));
                if(o.kind==Color)btn->setStyleSheet(q("border-left:16px solid "+text+";"));
                rows.push_back(btn);
                if(file){
                    btn->setToolTip(q(prefs[o.key]));
                    rows.push_back(button("×",Left+320,y,36,35,[this,option=&o]{
                        if(!collect())return;
                        prefs.data[option->key].clear();
                        if(option->kind==ImageFile)prefs.data[page==3?"avatar_use_custom":"bg_use_custom"]="0";
                        rebuild();refresh();
                    }));
                }
            }
            y+=43;
        }
    }
    void refresh(){
        comment->setVisible(!settingsOnly&&!prefs.n("preview_hide_comment"));
        captionLabel->setVisible(!settingsOnly&&!prefs.n("preview_hide_comment"));
        preview->setGeometry(18,59,514,settingsOnly||prefs.n("preview_hide_comment")?438:368);
        frame=render(source,prefs,error);
        preview->update();
        if(frame.isNull())status->setText(q(error));
        else status->setText(q(std::to_string(frame.width())+" × "+std::to_string(frame.height())+"   ·   "+
            (settingsOnly?"Образец":"Подтвердите отправку в Telegram")));
    }
    bool finish(int action){
        if(!collect())return false;
        for(auto &part:source.parts)if(part.original&&!valid(part.original)){
            status->setText(q("Исходное сообщение больше недоступно."));return false;
        }
        refresh();
        if(frame.isNull())return false;
        if(action==4){
            QGuiApplication::clipboard()->setImage(frame);
            status->setText(q("Изображение скопировано"));
        }else if(action==5){
            auto path=output(frame,prefs);
            if(path.empty())throw std::runtime_error("image");
            status->setText(q("Сохранено в папку экспорта"));
            status->setToolTip(q(pathText(path)));
        }else{
            if(!chat || chat->history()!=history || !chat->root->isVisible() || !chat->field){
                status->setText(q("Чат изменился или не поддерживает отправку. Откройте цитату заново."));return false;
            }
            auto caption=prefs.n("preview_hide_comment")?QString():comment->toPlainText();
            auto field=chat->field;
            if(field && (field->getLastText()!=initial || (!commandMode && !initial.isEmpty()&&!caption.isEmpty()))){
                status->setText(q("Сохраните текущий черновик перед добавлением подписи."));return false;
            }
            auto prior=field?field->getTextWithTags():TextWithTags{};
            auto image=action==3?makeSticker(frame):frame;
            auto bytes=action==1?QByteArray():encoded(image,action==3);
            if(action!=1 && bytes.isEmpty()){
                status->setText(q("Ошибка записи вложения."));return false;
            }
            if(field && (!caption.isEmpty()||commandMode))chat->replace(caption,false);
            panel->hide();
            const auto accepted=chat->modern
                ?Sections::attach(chat->modern,image,bytes,action==1)
                :Sections::attach(chat->legacy(),image,bytes,action==1);
            if(!accepted){
                if(field)field->setTextWithTags(prior);
                status->setText(q("Не удалось прикрепить изображение в этом чате."));
                panel->show();return false;
            }
            panel->close();return true;
        }
        if(!panel->isVisible()){
            if(commandMode&&chat&&chat->field&&chat->field->getLastText()==initial)chat->replace({},false);
            if(chat)chat->show(str(status->text()));
            panel->close();
        }
        return true;
    }
    bool eventFilter(QObject *obj,QEvent *event) override {
        const auto type=event->type();
        if(obj==preview&&type==QEvent::Paint){
            QPainter p(preview);
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.fillRect(preview->rect(),QColor(9,16,24));
            if(frame.isNull()){
                p.setPen(QColor(193,217,234));
                p.drawText(preview->rect().adjusted(20,10,-20,-10),Qt::TextWordWrap|Qt::AlignCenter,q(error));
            }else rounded(p,preview->rect(),frame,0,false);
            return true;
        }
        const bool key=type==QEvent::KeyPress;
        auto k=key?static_cast<QKeyEvent*>(event)->key():0;
        if(key&&k==Qt::Key_Escape){panel->close();return true;}
        if(key && k==Qt::Key_Return && std::any_of(fields.begin(),fields.end(),[&](const auto &entry){return entry.first==obj;})){
            if(collect())refresh();return true;
        }
        auto it=clicks.find(obj);
        if(it==clicks.end())return false;
        if(type==QEvent::MouseButtonPress&&static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton)pressed=obj;
        if((type==QEvent::MouseButtonRelease&&std::exchange(pressed,nullptr)==obj
            &&static_cast<QWidget*>(obj)->rect().contains(static_cast<QMouseEvent*>(event)->pos()))
            || (key&&(k==Qt::Key_Return||k==Qt::Key_Space))){
            auto fn=it->second;
            QMetaObject::invokeMethod(this,[this,fn]{
                try{fn();}catch(...){status->setText(q("Не удалось выполнить действие. Проверьте файл и настройки."));}
            },Qt::QueuedConnection);
        }
        return false;
    }
};
void settings(){
    try{
        QWidget *host=QApplication::activeWindow();
        if(!host)for(auto w:QApplication::topLevelWidgets())if(w->isVisible()&&w->isWidgetType()){host=w;break;}
        auto ui=new Editor(host,nullptr,example(),true,false);
        ui->start(0);
    }catch(...){}
}
void open(Chat *chat,const J &recipe,const J &args){
    auto tool=get(recipe,"quote_tool");
    bool command=get(args,"mode")=="command";
    if(!tool.empty()){
        if(command)chat->replace({},false);
        if(tool=="stats"){
            auto value=stats();
            S line="Quotify+   ·   "+std::to_string(value.value("total",0))+" цитат\nПо сообщениям   "+std::to_string(value.value("normal",0))
                +"     Свой текст   "+std::to_string(value.value("fake",0))+"\n";
            for(auto &[key,count]:value.items())if(key.starts_with("."))line+="\n"+key+"    "+count.dump();
            chat->show(line);return;
        }
        settings();return;
    }
    auto data=capture(chat,recipe);
    if(data.parts.empty()){chat->show("Цитата недоступна для этого сообщения.");return;}
    auto cmd=data.command;
    auto &prefs=config();
    const int action=std::clamp(prefs.n("after_gen_action"),0,5);
    if(action==0){
        auto ui=new Editor(chat->root->window(),chat,std::move(data),false,command,recipe);
        if(ui->ready())try{stats(false,cmd);}catch(...){}
        ui->start(0);
        return;
    }
    S error;
    auto frame=render(data,prefs,error);
    if(frame.isNull()){chat->show(error.empty()?"Не удалось создать цитату.":error);return;}
    if(command)chat->replace({},false);
    try{stats(false,cmd);}catch(...){}
    if(action==4){
        QGuiApplication::clipboard()->setImage(frame);
        chat->show("Изображение скопировано");
        return;
    }
    if(action==5){
        auto path=output(frame,prefs);
        chat->show(path.empty()?"Не удалось сохранить изображение в папку экспорта.":"Сохранено в папку экспорта");
        return;
    }
    if(!chat->field){
        QGuiApplication::clipboard()->setImage(frame);
        chat->show("В этом чате нельзя отправить вложение. Цитата скопирована в буфер обмена.");
        return;
    }
    const bool sticker=action==3;
    const auto image=sticker?makeSticker(frame):frame;
    const auto bytes=action==1?QByteArray():encoded(image,sticker);
    if(action!=1&&bytes.isEmpty()){chat->show("Ошибка записи вложения.");return;}
    const bool accepted=chat->modern
        ?Sections::attach(chat->modern,image,bytes,action==1)
        :Sections::attach(chat->legacy(),image,bytes,action==1);
    if(!accepted)chat->show("Не удалось прикрепить изображение в этом чате.");
}
} // namespace Quote
