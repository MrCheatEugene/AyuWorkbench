namespace Quote {
struct Part {
    S text,name,firstName,mediaTitle,description,fileName,fileSize,transcript;
    QImage avatar,status;
    std::vector<QImage> media;
    int color=0;
    struct Span { int start,end; EntityType type; QImage emoji; };
    std::vector<Span> entities;
    bool link=false,hasAttachment=false;
    FullMsgId original,voice;
    std::shared_ptr<Data::PhotoMedia> loadedPhoto;
    std::shared_ptr<Data::DocumentMedia> loadedDocument;
    std::vector<std::shared_ptr<Data::PhotoMedia>> album;
};
struct Source {
    std::vector<Part> parts;
    bool forceAvatar=false,forceBackground=false;
    S command;
    uint32_t seed=uint32_t(GetTickCount64());
};
QImage readImage(const fs::path &path){
    std::error_code ec;
    if(path.empty()||!fs::is_regular_file(path,ec)||fs::file_size(path,ec)>50*1024*1024)return {};
    QImageReader reader(QString::fromStdWString(path.wstring()));
    const auto size=reader.size();
    if(!size.isValid()||int64_t(size.width())*size.height()>64000000)return {};
    if(size.width()>2400||size.height()>2400)reader.setScaledSize(size.scaled(2400,2400,Qt::KeepAspectRatio));
    reader.setAutoTransform(true);
    return reader.read();
}
QImage smaller(QImage image,int limit=1200){
    if(image.width()>limit||image.height()>limit)image=image.scaled(limit,limit,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    image.setDevicePixelRatio(1);
    return image;
}
QImage thumbnail(DocumentData *doc){
    if(!doc||doc->forbidsFileSave())return {};
    if(auto view=doc->activeMediaView()){
        if(doc->sticker())if(auto sticker=view->getStickerLarge())return smaller(sticker->original());
        if(auto image=view->goodThumbnail())return smaller(image->original());
        if(auto image=view->thumbnail())return smaller(image->original());
    }
    return {};
}
QImage emoji(Main::Session &session,uint64_t id){
    if(!id)return {};
    return smaller(thumbnail(session.data().document(id).get()),160);
}
PeerData *resolve(Main::Session &session,const S &who){
    auto &data=session.data();
    if(who.empty())return nullptr;
    if(who[0]=='@')return data.peerByUsername(q(who.substr(1)));
    if(who[0]=='+'){
        S digits;
        for(auto c:who)if(c>='0'&&c<='9')digits+=c;
        if(!digits.empty())return data.userByPhone(q(digits));
        return nullptr;
    }
    if(who.size()<=16&&who.find_first_not_of("0123456789")==S::npos){
        uint64_t id=std::stoull(who);
        if(id&&id<0x1000000000000ULL)if(auto user=data.userLoaded(UserId(id)))return user;
        return data.userByPhone(q(who));
    }
    if(who.find(' ')==S::npos)return data.peerByUsername(q(who));
    return nullptr;
}
void author(Part &part,PeerData *peer,Main::Session &session){
    if(!peer)return;
    part.name=str(peer->name());
    part.firstName=str(peer->shortName());
    part.color=peer->colorIndex();
    Ui::PeerUserpicView view;
    auto image=PeerData::GenerateUserpicImage(peer,view,480,0);
    if(!image.isNull())part.avatar=smaller(image,480);
    part.status=emoji(session,peer->emojiStatusId().documentId);
}
void attachment(Part &part,HistoryItem *item){
    auto media=item->media();
    if(!media||!item->allowsForward()||media->ttlSeconds())return;
    part.hasAttachment=true;
    part.original=item->fullId();
    if(media->hasSpoiler()){part.mediaTitle="▧  Спойлер";return;}
    auto add=[&](QImage image){
        if(!image.isNull()&&part.media.size()<10)part.media.push_back(smaller(image,part.media.empty()?1200:540));
    };
    if(auto page=media->webpage()){
        part.link=true;
        part.mediaTitle=str(page->siteName)+(page->siteName.isEmpty()?"":"  ·  ")+str(page->title);
        part.description=str(page->description.text.left(420));
    }
    if(auto photo=media->photo()){
        auto view=photo->activeMediaView();
        if(!view)view=photo->createMediaView();
        if(view){
            part.loadedPhoto=view;
            if(!view->loaded()&&config().n("quote_render_image"))photo->load(Data::FileOrigin(item->fullId()),LoadFromCloudOrLocal,false);
            for(auto size:{Data::PhotoSize::Large,Data::PhotoSize::Thumbnail,Data::PhotoSize::Small}){
                if(auto image=view->image(size)){add(image->original());break;}
            }
        }
    }
    if(auto doc=media->document();doc && !doc->forbidsFileSave()){
        if(doc->hasThumbnail()&&config().n("quote_render_image")){
            part.loadedDocument=doc->createMediaView();
            if(!part.loadedDocument->thumbnail())doc->loadThumbnail(Data::FileOrigin(item->fullId()));
        }
        add(thumbnail(doc));
        const int seconds=int(doc->duration()/1000);
        const auto duration=seconds>0?"  ·  "+std::to_string(seconds/60)+":"+(seconds%60<10?"0":"")+std::to_string(seconds%60):S{};
        if(doc->isVoiceMessage()||doc->isVideoMessage()){
            part.mediaTitle=(doc->isVoiceMessage()?"◉  Голосовое сообщение":"◉  Видеосообщение")+duration;
            part.voice=item->fullId();
            auto &transcribes=item->history()->session().api().transcribes();
            part.transcript=str(transcribes.entry(item).result.left(5000));
        }else if(auto song=doc->song()){
            part.mediaTitle="♫  "+str(song->title)+duration;
            part.description=str(song->performer);
        }else if(doc->isVideoFile()){
            part.mediaTitle="▶  Видео"+duration;
        }else if(!doc->sticker()&&!part.link){
            part.fileName=str(doc->filename());
            auto size=doc->size;
            part.fileSize=size>=1048576?std::to_string(size/1048576)+" МБ":std::to_string((size+1023)/1024)+" КБ";
        }
    }else if(auto poll=media->poll()){
        part.mediaTitle="▤  "+str(poll->question.text);
        for(auto &a:poll->answers){
            part.description+="○  "+str(a.text.text)+"   "+std::to_string(a.votes)+"\n";
        }
        part.description+=std::to_string(poll->totalVoters)+" голосов";
    }else if(auto c=media->sharedContact()){
        part.mediaTitle="◎  "+str(c->firstName)+" "+str(c->lastName);
        part.description=str(c->phoneNumber);
    }else if(auto gift=media->giveawayStart()){
        part.mediaTitle="★  Розыгрыш  ·  "+std::to_string(gift->quantity)+" призов";
        part.description=str(gift->additionalPrize);
    }else if(auto result=media->giveawayResults()){
        part.mediaTitle="★  Результаты розыгрыша";
        part.description="Победителей  ·  "+std::to_string(result->winnersCount);
    }else if(media->location()){
        part.mediaTitle="⌖  Геопозиция";
        part.description=str(media->clipboardText().expanded.left(300));
    }else if(std::string_view(typeid(*media).name()).ends_with("::MediaDice")){
        const auto dice=static_cast<Data::MediaDice*>(media);
        part.mediaTitle=str(dice->emoji())+"   "+std::to_string(dice->value());
    }
    if(part.media.empty() && media->hasReplyPreview() && media->replyPreviewLoaded()){
        if(auto image=media->replyPreview())add(image->original());
    }
    if(part.media.empty()&&part.mediaTitle.empty()&&part.fileName.empty()&&part.text.empty())
        part.mediaTitle=str(media->notificationText().text);
}
Source capture(Chat *chat,const J &recipe){
    auto h=chat->history();
    auto &session=h->session();
    auto &opts=recipe.at("options");
    Source result;
    result.forceBackground=opts.at("bg");
    result.forceAvatar=opts.at("avatar");
    result.command=get(opts,"command");
    const auto who=get(opts,"who");
    auto replacement=resolve(session,who);
    for(auto &entry:recipe.at("items")){
        Part part;
        part.text=get(entry,"text");
        part.name=get(entry,"author");
        PeerData *from=session.user().get();
        if(entry.contains("id")){
            auto item=session.data().message(h->peer->id,MsgId(entry.at("id").get<long long>()));
            if(!item||!item->isRegular()||!item->allowsForward())return {};
            part.original=item->fullId();
            from=item->originalSender();
            if(!from)from=item->author();
            if(opts.value("fragment",false)){
                if(!item->originalText().text.contains(q(part.text)))return {};
            } else {
                for(auto &entity:item->originalText().entities){
                    auto &span=part.entities.emplace_back(Part::Span{entity.offset(),entity.offset()+entity.length(),entity.type()});
                    if(span.type==EntityType::CustomEmoji && part.entities.size()<=96){
                        auto id=entity.data().toULongLong();
                        if(id)span.emoji=emoji(session,id);
                    }
                }
                attachment(part,item);
                if(auto group=session.data().groups().find(item);group && recipe["items"].size()==1){
                    for(auto other:group->items){
                        if(other.get()==item || !other->allowsForward())continue;
                        Part extra;
                        attachment(extra,other);
                        if(extra.loadedPhoto)part.album.push_back(extra.loadedPhoto);
                        for(auto &photo:extra.media)if(part.media.size()<10)part.media.push_back(smaller(photo,540));
                        if(part.text.empty())part.text=str(other->originalText().text);
                    }
                }
            }
        }
        if(who.empty()||replacement){
            author(part,replacement?replacement:from,session);
            if(!config().n("use_contact_data")&&who.empty()&&from&&!from->username().isEmpty())
                part.firstName=part.name="@"+str(from->username());
        }
        else part.name=who;
        result.parts.push_back(std::move(part));
    }
    return result;
}
} // namespace Quote
