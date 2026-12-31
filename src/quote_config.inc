// Quotify+ 6.2 format. Only visual preferences and local paths are accepted.
// No credentials, remote file references or captured messages are persisted.
namespace Quote {
namespace fs=std::filesystem;
S trim(const S &text){return str(q(text).trimmed());}
fs::path local(S name){
    if(name.empty()||name.size()>2048)return {};
    auto value=q(name).toStdWString();
    if(value.size()<3||!iswalpha(value[0])||value[1]!=L':'||(value[2]!=L'\\'&&value[2]!=L'/'))return {};
    return fs::path(value);
}
fs::path folder(){
    wchar_t buffer[32768]={};
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",buffer,32768);
    if(!n||n>=32768)throw std::runtime_error("LOCALAPPDATA");
    return fs::path(buffer)/L"AyuWorkbench"/L"Quotify";
}
S pathText(const fs::path &path){return str(QString::fromStdWString(path.wstring()));}
enum Kind { Toggle,Number,Choice,Color,String,ImageFile,FontFile,Command };
struct Option {
    int page;
    const char *key,*label;
    Kind kind;
    S value;
    double lo=0,hi=0;
    std::vector<S> choices;
};
const std::vector<S> pages={"Макет","Цвета","Шрифт","Аватар","Фон","Эффекты","Медиа","Текст","Результат","Команды .q","Команды .fq","Эмодзи"};
const std::vector<Option> options={
    {0,"quote_style","Макет",Choice,"0",0,3,{"Аватар слева","Аватар справа","Вертикальный","Облако"}},
    {0,"vertical_text_align","Выравнивание",Choice,"1",0,2,{"Слева","По центру","Справа"}},
    {0,"text_offset_x","Текст · X",Number,"0",-250,250},
    {0,"text_offset_y","Текст · Y",Number,"0",-250,250},
    {0,"line_spacing","Межстрочный отступ",Number,"0",0,64},
    {0,"author_prefix","Префикс имени",String,"— "},
    {0,"cloud_author_prefix","Префикс в облаке",String,""},
    {0,"ignore_last_name","Только имя",Toggle,"0"},
    {1,"text_color_hex","Текст",Color,"#FFFFFF"},
    {1,"author_color_hex","Имя",Color,"#B4B4B4"},
    {1,"cloud_bubble_color","Облако",Color,"#1E1E1E"},
    {1,"cloud_bubble_opacity","Плотность облака, %",Number,"84",0,100},
    {1,"use_profile_color","Цвет профиля в облаке",Toggle,"1"},
    {1,"link_color_hex","Ссылки",Color,"#58AEFF"},
    {1,"code_bg_color","Фон кода",Color,"#12161C"},
    {1,"quote_stripe_color","Полоса цитаты",Color,"#FFFFFF"},
    {2,"font_family","Семейство",String,"Segoe UI"},
    {2,"custom_font_path","Файл TTF / OTF",FontFile,""},
    {2,"quote_font_size","Кегль текста",Number,"40",14,96},
    {2,"author_font_size","Кегль имени",Number,"32",12,84},
    {2,"cloud_quote_font_size","Текст в облаке",Number,"40",14,96},
    {2,"cloud_author_font_size","Имя в облаке",Number,"32",12,84},
    {2,"font_bold","Полужирный",Toggle,"0"},
    {2,"font_italic","Курсив",Toggle,"0"},
    {3,"show_avatar","Показывать аватар",Toggle,"1"},
    {3,"avatar_size","Размер",Number,"400",50,450},
    {3,"cloud_avatar_size","Размер в облаке",Number,"80",40,220},
    {3,"avatar_rounding","Скругление, %",Number,"100",0,100},
    {3,"avatar_use_custom","Свой по умолчанию",Toggle,"0"},
    {3,"avatar_custom_path","Файл аватара",ImageFile,""},
    {3,"unknown_author_label","Без имени",String,"Неизвестен"},
    {3,"use_contact_data","Имена из контактов",Toggle,"1"},
    {4,"bg_style","Стиль фона",Choice,"1",0,7,{"Без стиля","Размытие","Мокрое стекло","Старый ТВ","Пиксели","Сплошной","Градиент","Волны"}},
    {4,"bg_use_custom","Свой по умолчанию",Toggle,"0"},
    {4,"bg_custom_path","Файл фона",ImageFile,""},
    {4,"use_random_bg","Случайный без фото",Toggle,"1"},
    {4,"bg_dimming","Затемнение, %",Number,"76",0,100},
    {4,"custom_bg_color","Цвет фона",Color,"#101724"},
    {4,"bg_gradient_color1","Начало градиента",Color,"#FF8040"},
    {4,"bg_gradient_color2","Конец градиента",Color,"#8040FF"},
    {5,"bg_filter","Фильтр",Choice,"0",0,7,{"Без фильтра","Чёрно-белый","Сепия","Инверсия","Постеризация","Окрашивание","Контраст","Тиснение"}},
    {5,"bg_blur_radius","Размытие",Number,"60",0,150},
    {5,"bg_glass_blur_radius","Размытие стекла",Number,"60",0,150},
    {5,"bg_glass_opacity","Плотность стекла, %",Number,"80",0,100},
    {5,"bg_tv_noise_intensity","Шум, %",Number,"60",0,100},
    {5,"bg_pixel_size","Пиксель",Number,"20",1,150},
    {5,"bg_waves_amplitude","Амплитуда волн",Number,"5",0,120},
    {5,"bg_waves_frequency","Частота волн",Number,"0.1",0,1},
    {6,"quote_render_image","Вложения",Toggle,"1"},
    {6,"quote_multiple_media","Альбомы",Toggle,"1"},
    {6,"quote_image_radius","Скругление медиа, %",Number,"5",0,100},
    {6,"quote_image_size_horizontal","Ширина медиа, %",Number,"100",10,100},
    {6,"quote_image_size_vertical","Высота медиа, %",Number,"100",10,200},
    {6,"quote_text_reduction","Уменьшить текст, %",Number,"14",0,70},
    {6,"quote_link_preview","Карточки ссылок",Toggle,"1"},
    {6,"enable_transcription","Расшифровка AyuGram",Toggle,"1"},
    {7,"render_markdown","Разметка",Toggle,"1"},
    {7,"spoiler_opacity","Спойлеры, %",Number,"80",0,100},
    {7,"filter_posterize_levels","Уровни постеризации",Number,"4",2,32},
    {7,"filter_colorize_black","Тени",Color,"#000000"},
    {7,"filter_colorize_white","Света",Color,"#FFD700"},
    {7,"filter_contrast_factor","Контраст",Number,"2.0",0,5},
    {7,"attach_label_file","Подпись файла",String,"[{name}.{ext} · {size}]"},
    {7,"attach_label_none","Прочие вложения",String,"[вложение]"},
    {8,"after_gen_action","После создания",Choice,"1",0,5,{"Предпросмотр","Фото","Файл PNG","Стикер WebP","В буфер","Сохранить"}},
    {8,"preview_hide_comment","Скрыть подпись",Toggle,"0"},
    {8,"show_quote_context_menu","Пункт в меню",Toggle,"1"},
    {8,"fake_name_separator","Разделитель автора",String,"|"},
    {8,"trans_offset_x","Расшифровка · X",Number,"0",-200,200},
    {8,"trans_offset_y","Расшифровка · Y",Number,"0",-200,200},
    {8,"export_path","Папка экспорта",String,""},
    {9,"q_default","Цитата",Command,".q"},
    {9,"q_force_bg","С фоном",Command,".qb"},
    {9,"q_force_ava","С аватаром",Command,".qa"},
    {9,"q_force_both","С обоими",Command,".qm"},
    {10,"fq_default","Свой текст",Command,".fq"},
    {10,"fq_force_bg","С фоном",Command,".fqb"},
    {10,"fq_force_ava","С аватаром",Command,".fqa"},
    {10,"fq_force_both","С обоими",Command,".fqm"},
    {11,"show_name_emoji","Статус после имени",Toggle,"0"},
    {11,"render_tg_emoji","Эмодзи Telegram",Toggle,"1"},
    {11,"emoji_size_percent","Размер эмодзи, %",Number,"125",50,250},
    {11,"emoji_visual_percent","Картинка эмодзи, %",Number,"150",50,250},
    {11,"emoji_y_offset","Смещение эмодзи",Number,"0",-80,80},
};
struct Config {
    std::map<S,S> data;
    Config(){for(auto &o:options)data[o.key]=o.value;}
    const S &operator[](const S &key) const{return data.at(key);}
    double real(const S &key) const{return std::stod(data.at(key));}
    int n(const S &key) const{return int(real(key));}
    QColor color(const S &key) const{return QColor::fromString(q(data.at(key)));}
    bool set(const Option &o,S value){
        if(value.size()>2048)return false;
        if(o.kind==Toggle){if(value!="1"&&value!="0")return false;}
        if(o.kind==Color && (value.size()!=7||value[0]!='#'||!QColor::fromString(q(value)).isValid()))return false;
        if(o.kind==Number||o.kind==Choice){
            size_t end=0;
            double v=0;
            try{v=std::stod(value,&end);}catch(...){return false;}
            if(end!=value.size()||!std::isfinite(v)||v<o.lo||v>o.hi||(o.kind==Choice&&int(v)!=v))return false;
        }
        if(o.kind==Command){
            if(value.size()<2||value.size()>42||value[0]!='.'||value.find_first_of(" \n\t\r")!=S::npos)return false;
            value=str(q(value).toLower());
            if(value!=o.value){
                for(auto &other:options)if(other.kind==Command && other.key!=o.key
                    && (value==other.value||value==data[other.key]))return false;
                for(auto &[key,t]:tools)if((" "+t.commands+" ").find(" "+value+" ")!=S::npos)return false;
            }
        }
        if((o.kind==FontFile||o.kind==ImageFile||S(o.key)=="export_path")&&!value.empty()&&local(value).empty())return false;
        data[o.key]=value;
        return true;
    }
    void load(const fs::path &file,bool importing){
        if(!fs::is_regular_file(file)||fs::file_size(file)>256*1024)throw std::runtime_error("config");
        std::ifstream in(file,std::ios::binary);
        S raw((std::istreambuf_iterator<char>(in)),{});
        auto start=raw.find('{');
        if(start==S::npos)throw std::runtime_error("json");
        auto obj=J::parse(raw.substr(start));
        if(obj.contains("settings"))obj=J(obj["settings"]);
        int seen=0;
        for(auto &o:options)if(obj.contains(o.key)){
            // An imported template cannot select a local file or redirect exports.
            if(importing&&(o.kind==FontFile||o.kind==ImageFile||S(o.key)=="export_path"))continue;
            auto &v=obj.at(o.key);
            auto text=v.is_boolean()?S(v.get<bool>()?"1":"0"):v.is_string()?v.get<S>():v.dump();
            if(set(o,text))++seen;
        }
        if(!seen)throw std::runtime_error("empty config");
    }
    void save(fs::path file,bool bundle=false) const {
        J obj=J::object();
        for(auto &o:options){
            if(o.kind==Toggle)obj[o.key]=bool(n(o.key));
            else if(o.kind==Choice)obj[o.key]=n(o.key);
            else obj[o.key]=data.at(o.key);
        }
        std::ofstream out(file,std::ios::binary);
        if(bundle)out<<"# Quotify+ Config v6.2.0\n\n";
        out<<(bundle?J{{"version",1},{"plugin_version","6.2.0"},{"timestamp",std::time(nullptr)},{"settings",obj}}:obj).dump(2);
        if(!out.flush())throw std::runtime_error("write");
    }
};
Config &config(){
    static Config prefs=[]{
        Config value;
        try{value.load(folder()/L"preferences.json",false);}catch(...){}
        return value;
    }();
    return prefs;
}
void persist(const Config &prefs){
    auto path=folder();
    fs::create_directories(path);
    prefs.save(path/L"preferences.tmp");
    if(!MoveFileExW((path/L"preferences.tmp").c_str(),(path/L"preferences.json").c_str(),MOVEFILE_REPLACE_EXISTING))
        throw std::runtime_error("save");
    config()=prefs;
}
S canonical(const S &token){
    auto lower=str(q(token).toLower());
    if(lower==".quote"||lower==".quote2"||lower==".quote3"||lower==".qset"||lower==".qstats")return lower;
    for(auto &o:options)if(o.kind==Command&&config()[o.key]==lower)return o.value;
    return {};
}
J stats(bool reset=false,S command={}){
    const auto dir=folder();
    fs::create_directories(dir);
    auto path=dir/L"counts.json";
    J value=J::object();
    if(!reset&&fs::is_regular_file(path)&&fs::file_size(path)<32768){
        std::ifstream stream(path);
        auto parsed=J::parse(stream,nullptr,false);
        if(parsed.is_object())value=parsed;
    }
    if(!command.empty()){
        for(auto &key:{S("total"),command.starts_with(".fq")?S("fake"):S("normal"),command})
            value[key]=value.value(key,0)+1;
    }
    if(reset||!command.empty())std::ofstream(path)<<value.dump();
    return value;
}
} // namespace Quote
