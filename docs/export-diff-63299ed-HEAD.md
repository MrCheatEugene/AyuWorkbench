# AyuGram Desktop export diff

Commits: `63299ed9de` to `62ec1229b6`. Working-tree changes are excluded.

The list describes source-level export declarations. A class export can generate multiple PE symbols.

## Removed export declarations

### api_common.h (1)

`Telegram/SourceFiles/api/api_common.h`

```cpp
__declspec(dllexport) explicit SendAction( not_null<Data::Thread*> thread, SendOptions options = SendOptions());
```

### apiwrap.h (84)

`Telegram/SourceFiles/apiwrap.h`

```cpp
__declspec(dllexport) void savePinnedOrder(Data::Folder *folder);
__declspec(dllexport) void savePinnedOrder(not_null<Data::Forum*> forum);
__declspec(dllexport) void savePinnedOrder(not_null<Data::SavedMessages*> saved);
__declspec(dllexport) void toggleHistoryArchived( not_null<History*> history, bool archived, Fn<void()> callback);
__declspec(dllexport) void requestMessageData(PeerData *peer, MsgId msgId, Fn<void()> done);
__declspec(dllexport) void requestContacts();
__declspec(dllexport) void requestDialogs(Data::Folder *folder = nullptr);
__declspec(dllexport) void requestPinnedDialogs(Data::Folder *folder = nullptr);
__declspec(dllexport) void reloadPinnedDialogs(Data::Folder *folder = nullptr);
__declspec(dllexport) void requestMoreBlockedByDateDialogs();
__declspec(dllexport) void requestMoreDialogsIfNeeded();
__declspec(dllexport) void requestWallPaper( const QString &slug, Fn<void(const Data::WallPaper &)> done, Fn<void()> fail);
__declspec(dllexport) void requestFullPeer(not_null<PeerData*> peer);
__declspec(dllexport) void reloadFullPeer(not_null<PeerData*> peer);
__declspec(dllexport) void requestPeerSettings(not_null<PeerData*> peer);
__declspec(dllexport) void refreshFileReference( Data::FileOrigin origin, FileReferencesHandler &&handler);
__declspec(dllexport) void refreshFileReference( Data::FileOrigin origin, not_null<Storage::DownloadMtprotoTask*> task, int requestId, const QByteArray &current);
__declspec(dllexport) void requestChangelog( const QString &sinceVersion, Fn<void(const MTPUpdates &result)> callback);
__declspec(dllexport) void requestDeepLinkInfo( const QString &path, Fn<void(TextWithEntities message, bool updateRequired)> callback);
__declspec(dllexport) void requestTermsUpdate();
__declspec(dllexport) void acceptTerms(bytes::const_span termsId);
__declspec(dllexport) void checkChatInvite( const QString &hash, FnMut<void(const MTPChatInvite &)> done, Fn<void(const MTP::Error &)> fail);
__declspec(dllexport) void checkFilterInvite( const QString &slug, FnMut<void(const MTPchatlists_ChatlistInvite &)> done, Fn<void(const MTP::Error &)> fail);
__declspec(dllexport) void processFullPeer( not_null<PeerData*> peer, const MTPmessages_ChatFull &result);
__declspec(dllexport) void migrateChat( not_null<ChatData*> chat, FnMut<void(not_null<ChannelData*>)> done, Fn<void(const QString &)> fail = nullptr);
__declspec(dllexport) void markContentsRead( const base::flat_set<not_null<HistoryItem*>> &items);
__declspec(dllexport) void markContentsRead(not_null<HistoryItem*> item);
__declspec(dllexport) void deleteAllFromParticipant( not_null<ChannelData*> channel, not_null<PeerData*> from);
__declspec(dllexport) void deleteAllReactionsFromParticipant( not_null<PeerData*> peer, not_null<PeerData*> participant, MsgId originMsgId, const Data::ReactionId &originReaction);
__declspec(dllexport) void deleteParticipantReaction( not_null<PeerData*> peer, MsgId msgId, not_null<PeerData*> participant, const Data::ReactionId &reaction);
__declspec(dllexport) void deleteSublistHistory( not_null<ChannelData*> parentChat, not_null<PeerData*> sublistPeer);
__declspec(dllexport) void requestWebPageDelayed(not_null<WebPageData*> page);
__declspec(dllexport) void clearWebPageRequest(not_null<WebPageData*> page);
__declspec(dllexport) void clearWebPageRequests();
__declspec(dllexport) void scheduleStickerSetRequest(uint64 setId, uint64 access);
__declspec(dllexport) void requestStickerSets();
__declspec(dllexport) void saveStickerSets( const Data::StickersSetsOrder &localOrder, const Data::StickersSetsOrder &localRemoved, Data::StickersType type);
__declspec(dllexport) void updateStickers();
__declspec(dllexport) void updateSavedGifs();
__declspec(dllexport) void updateMasks();
__declspec(dllexport) void updateCustomEmoji();
__declspec(dllexport) void requestSpecialStickersForce( bool faved, bool recent, bool attached);
__declspec(dllexport) void setGroupStickerSet( not_null<ChannelData*> megagroup, const StickerSetIdentifier &set);
__declspec(dllexport) void setGroupEmojiSet( not_null<ChannelData*> megagroup, const StickerSetIdentifier &set);
__declspec(dllexport) void joinChannel(not_null<ChannelData*> channel);
__declspec(dllexport) void leaveChannel(not_null<ChannelData*> channel);
__declspec(dllexport) void requestNotifySettings(const MTPInputNotifyPeer &peer);
__declspec(dllexport) void updateNotifySettingsDelayed(not_null<const Data::Thread*> thread);
__declspec(dllexport) void updateNotifySettingsDelayed(not_null<const PeerData*> peer);
__declspec(dllexport) void updateNotifySettingsDelayed(Data::DefaultNotify type);
__declspec(dllexport) void saveDraftToCloudDelayed(not_null<Data::Thread*> thread);
__declspec(dllexport) void clearHistory(not_null<PeerData*> peer, bool revoke);
__declspec(dllexport) void deleteConversation(not_null<PeerData*> peer, bool revoke);
__declspec(dllexport) void resolveJumpToDate( Dialogs::Key chat, const QDate &date, Fn<void(not_null<PeerData*>, MsgId)> callback);
__declspec(dllexport) void requestHistory( not_null<History*> history, MsgId messageId, SliceType slice);
__declspec(dllexport) void requestSharedMedia( not_null<PeerData*> peer, MsgId topicRootId, PeerId monoforumPeerId, Storage::SharedMediaType type, MsgId messageId, SliceType slice);
__declspec(dllexport) void readFeaturedSetDelayed(uint64 setId);
__declspec(dllexport) void sendAction(const SendAction &action);
__declspec(dllexport) void finishForwarding(const SendAction &action);
__declspec(dllexport) void forwardMessages( Data::ResolvedForwardDraft &&draft, SendAction action, FnMut<void()> &&successCallback = nullptr);
__declspec(dllexport) void shareContact( const QString &phone, const QString &firstName, const QString &lastName, const SendAction &action, Fn<void(bool)> done = nullptr);
__declspec(dllexport) void shareContact( not_null<UserData*> user, const SendAction &action, Fn<void(bool)> done = nullptr);
__declspec(dllexport) void applyAffectedMessages( not_null<PeerData*> peer, const MTPmessages_AffectedMessages &result);
__declspec(dllexport) void sendVoiceMessage( QByteArray result, VoiceWaveform waveform, crl::time duration, bool video, const SendAction &action);
__declspec(dllexport) void sendFiles( Ui::PreparedList &&list, SendMediaType type, std::shared_ptr<SendingAlbum> album, SendAction action);
__declspec(dllexport) void sendFile( const QByteArray &fileContent, SendMediaType type, const SendAction &action);
__declspec(dllexport) void editMedia( Ui::PreparedList &&list, SendMediaType type, TextWithTags &&caption, const SendAction &action);
__declspec(dllexport) void sendUploadedPhoto( FullMsgId localId, Api::RemoteFileInfo info, Api::SendOptions options);
__declspec(dllexport) void sendUploadedDocument( FullMsgId localId, Api::RemoteFileInfo file, Api::SendOptions options);
__declspec(dllexport) void cancelLocalItem(not_null<HistoryItem*> item);
__declspec(dllexport) void sendShortcutMessages( not_null<PeerData*> peer, BusinessShortcutId id);
__declspec(dllexport) void sendRichMessage( not_null<HistoryItem*> item, const MTPInputRichMessage &richMessage, SendAction action);
__declspec(dllexport) void sendRichMessage( std::shared_ptr<const Iv::RichPage> page, const MTPInputRichMessage &richMessage, SendAction action);
__declspec(dllexport) void sendMessage( MessageToSend &&message, std::optional<MsgId> localMessageId = std::nullopt);
__declspec(dllexport) void sendBotStart( std::shared_ptr<Ui::Show> show, not_null<UserData*> bot, PeerData *chat = nullptr, const QString &startTokenForChat = QString());
__declspec(dllexport) void sendInlineResult( not_null<UserData*> bot, not_null<InlineBots::Result*> data, SendAction action, std::optional<MsgId> localMessageId, Fn<void(bool)> done = nullptr);
__declspec(dllexport) void sendMessageFail( const MTP::Error &error, not_null<PeerData*> peer, uint64 randomId = 0, FullMsgId itemId = FullMsgId());
__declspec(dllexport) void sendMessageFail( const QString &error, not_null<PeerData*> peer, uint64 randomId = 0, FullMsgId itemId = FullMsgId());
__declspec(dllexport) void reloadContactSignupSilent();
__declspec(dllexport) void saveContactSignupSilent(bool silent);
__declspec(dllexport) void requestBotCommonGroups(not_null<UserData*> bot, Fn<void()> done);
__declspec(dllexport) void saveSelfBio(const QString &text);
__declspec(dllexport) void registerStatsRequest(MTP::DcId dcId, mtpRequestId id);
__declspec(dllexport) void unregisterStatsRequest(MTP::DcId dcId, mtpRequestId id);
```

### application.h (3)

`Telegram/SourceFiles/core/application.h`

```cpp
__declspec(dllexport) [[nodiscard]] Main::Domain &domain() const { return *_domain; }
__declspec(dllexport) [[nodiscard]] Main::Account &activeAccount() const;
__declspec(dllexport) bool hasActiveWindow(not_null<Main::Session *> session) const;
```

### data_document.h (1)

`Telegram/SourceFiles/data/data_document.h`

```cpp
class __declspec(dllexport) DocumentData final
```

### data_peer.h (108)

`Telegram/SourceFiles/data/data_peer.h`

```cpp
__declspec(dllexport) [[nodiscard]] bool isUser() const {
__declspec(dllexport) [[nodiscard]] bool isChat() const {
__declspec(dllexport) [[nodiscard]] bool isChannel() const {
__declspec(dllexport) [[nodiscard]] bool isBot() const;
__declspec(dllexport) [[nodiscard]] bool isSelf() const;
__declspec(dllexport) [[nodiscard]] bool isVerified() const;
__declspec(dllexport) [[nodiscard]] bool isPremium() const;
__declspec(dllexport) [[nodiscard]] bool isScam() const;
__declspec(dllexport) [[nodiscard]] bool isFake() const;
__declspec(dllexport) [[nodiscard]] bool isMegagroup() const;
__declspec(dllexport) [[nodiscard]] bool isBroadcast() const;
__declspec(dllexport) [[nodiscard]] bool isForum() const;
__declspec(dllexport) [[nodiscard]] bool isMonoforum() const;
__declspec(dllexport) [[nodiscard]] bool isGigagroup() const;
__declspec(dllexport) [[nodiscard]] bool isRepliesChat() const;
__declspec(dllexport) [[nodiscard]] bool isVerifyCodes() const;
__declspec(dllexport) [[nodiscard]] bool isFreezeAppealChat() const;
__declspec(dllexport) [[nodiscard]] bool sharedMediaInfo() const;
__declspec(dllexport) [[nodiscard]] bool savedSublistsInfo() const;
__declspec(dllexport) [[nodiscard]] bool hasStoriesHidden() const;
__declspec(dllexport) void setStoriesHidden(bool hidden);
__declspec(dllexport) [[nodiscard]] bool isAyuNoForwards() const;
__declspec(dllexport) [[nodiscard]] bool allowsForwarding() const;
__declspec(dllexport) [[nodiscard]] Data::RestrictionCheckResult amRestricted( ChatRestriction right) const;
__declspec(dllexport) [[nodiscard]] bool amAnonymous() const;
__declspec(dllexport) [[nodiscard]] bool canRevokeFullHistory() const;
__declspec(dllexport) [[nodiscard]] bool slowmodeApplied() const;
__declspec(dllexport) [[nodiscard]] rpl::producer<bool> slowmodeAppliedValue() const;
__declspec(dllexport) [[nodiscard]] int slowmodeSecondsLeft() const;
__declspec(dllexport) [[nodiscard]] bool canManageGroupCall() const;
__declspec(dllexport) [[nodiscard]] bool canManageRanks() const;
__declspec(dllexport) [[nodiscard]] bool amMonoforumAdmin() const;
__declspec(dllexport) [[nodiscard]] int starsPerMessage() const;
__declspec(dllexport) [[nodiscard]] int starsPerMessageChecked() const;
__declspec(dllexport) [[nodiscard]] Data::StarsRating starsRating() const;
__declspec(dllexport) [[nodiscard]] UserData *asBot();
__declspec(dllexport) [[nodiscard]] const UserData *asBot() const;
__declspec(dllexport) [[nodiscard]] UserData *asUser();
__declspec(dllexport) [[nodiscard]] const UserData *asUser() const;
__declspec(dllexport) [[nodiscard]] ChatData *asChat();
__declspec(dllexport) [[nodiscard]] const ChatData *asChat() const;
__declspec(dllexport) [[nodiscard]] ChannelData *asChannel();
__declspec(dllexport) [[nodiscard]] const ChannelData *asChannel() const;
__declspec(dllexport) [[nodiscard]] ChannelData *asMegagroup();
__declspec(dllexport) [[nodiscard]] const ChannelData *asMegagroup() const;
__declspec(dllexport) [[nodiscard]] ChannelData *asBroadcast();
__declspec(dllexport) [[nodiscard]] const ChannelData *asBroadcast() const;
__declspec(dllexport) [[nodiscard]] ChatData *asChatNotMigrated();
__declspec(dllexport) [[nodiscard]] const ChatData *asChatNotMigrated() const;
__declspec(dllexport) [[nodiscard]] ChannelData *asChannelOrMigrated();
__declspec(dllexport) [[nodiscard]] const ChannelData *asChannelOrMigrated() const;
__declspec(dllexport) [[nodiscard]] ChannelData *asMonoforum();
__declspec(dllexport) [[nodiscard]] const ChannelData *asMonoforum() const;
__declspec(dllexport) [[nodiscard]] int nameVersion() const;
__declspec(dllexport) [[nodiscard]] const QString &name() const;
__declspec(dllexport) [[nodiscard]] const QString &shortName() const;
__declspec(dllexport) [[nodiscard]] const QString &topBarNameText() const;
__declspec(dllexport) [[nodiscard]] QString username() const;
__declspec(dllexport) [[nodiscard]] QString editableUsername() const;
__declspec(dllexport) [[nodiscard]] const std::vector<QString> &usernames() const;
__declspec(dllexport) [[nodiscard]] bool isUsernameEditable(QString username) const;
__declspec(dllexport) [[nodiscard]] const base::flat_set<QString> &nameWords() const {
__declspec(dllexport) [[nodiscard]] const base::flat_set<QChar> &nameFirstLetters() const {
__declspec(dllexport) [[nodiscard]] bool userpicPhotoUnknown() const;
__declspec(dllexport) [[nodiscard]] PhotoId userpicPhotoId() const;
__declspec(dllexport) [[nodiscard]] bool userpicHasVideo() const;
__declspec(dllexport) [[nodiscard]] Data::FileOrigin userpicOrigin() const;
__declspec(dllexport) [[nodiscard]] Data::FileOrigin userpicPhotoOrigin() const;
__declspec(dllexport) [[nodiscard]] bool canPinMessages() const;
__declspec(dllexport) [[nodiscard]] bool canEditMessagesIndefinitely() const;
__declspec(dllexport) [[nodiscard]] bool canCreatePolls(bool forbidInForums = true) const;
__declspec(dllexport) [[nodiscard]] bool canCreateTodoLists(bool forbidInForums = true) const;
__declspec(dllexport) [[nodiscard]] bool canCreateTopics() const;
__declspec(dllexport) [[nodiscard]] bool canManageTopics() const;
__declspec(dllexport) [[nodiscard]] bool canPostStories() const;
__declspec(dllexport) [[nodiscard]] bool canEditStories() const;
__declspec(dllexport) [[nodiscard]] bool canDeleteStories() const;
__declspec(dllexport) [[nodiscard]] bool canManageGifts() const;
__declspec(dllexport) [[nodiscard]] bool canTransferGifts() const;
__declspec(dllexport) [[nodiscard]] bool canExportChatHistory() const;
__declspec(dllexport) [[nodiscard]] bool autoTranslation() const;
__declspec(dllexport) bool setAbout(const QString &newAbout);
__declspec(dllexport) [[nodiscard]] const QString &about() const {
__declspec(dllexport) [[nodiscard]] int paysPerMessage() const;
__declspec(dllexport) void clearPaysPerMessage();
__declspec(dllexport) [[nodiscard]] bool hideLinks() const;
__declspec(dllexport) [[nodiscard]] QString requestChatTitle() const;
__declspec(dllexport) [[nodiscard]] TimeId requestChatDate() const;
__declspec(dllexport) [[nodiscard]] UserData *businessBot() const;
__declspec(dllexport) [[nodiscard]] QString businessBotManageUrl() const;
__declspec(dllexport) void clearBusinessBot();
__declspec(dllexport) [[nodiscard]] QString phoneCountryCode() const;
__declspec(dllexport) [[nodiscard]] int registrationMonth() const;
__declspec(dllexport) [[nodiscard]] int registrationYear() const;
__declspec(dllexport) [[nodiscard]] TimeId nameChangeDate() const;
__declspec(dllexport) [[nodiscard]] TimeId photoChangeDate() const;
__declspec(dllexport) [[nodiscard]] BlockStatus blockStatus() const {
__declspec(dllexport) [[nodiscard]] bool isBlocked() const {
__declspec(dllexport) [[nodiscard]] LoadedStatus loadedStatus() const {
__declspec(dllexport) [[nodiscard]] TimeId messagesTTL() const;
__declspec(dllexport) void setMessagesTTL(TimeId period);
__declspec(dllexport) void setThemeToken(const QString &token);
__declspec(dllexport) [[nodiscard]] const QString &themeToken() const;
__declspec(dllexport) [[nodiscard]] bool hasActiveStories() const;
__declspec(dllexport) [[nodiscard]] bool hasUnreadStories() const;
__declspec(dllexport) [[nodiscard]] bool hasActiveVideoStream() const;
__declspec(dllexport) void setStoriesState(StoriesState state);
__declspec(dllexport) [[nodiscard]] int peerGiftsCount() const;
```

### data_session.h (28)

`Telegram/SourceFiles/data/data_session.h`

```cpp
__declspec(dllexport) [[nodiscard]] Groups &groups() {
__declspec(dllexport) [[nodiscard]] const Groups &groups() const {
__declspec(dllexport) [[nodiscard]] AiComposeTones &aiComposeTones() const {
__declspec(dllexport) [[nodiscard]] ChatFilters &chatsFilters() const {
__declspec(dllexport) [[nodiscard]] ShortcutMessages &shortcutMessages() const {
__declspec(dllexport) [[nodiscard]] SendActionManager &sendActionManager() const {
__declspec(dllexport) [[nodiscard]] CloudThemes &cloudThemes() const {
__declspec(dllexport) [[nodiscard]] Streaming &streaming() const {
__declspec(dllexport) [[nodiscard]] MediaRotation &mediaRotation() const {
__declspec(dllexport) [[nodiscard]] Histories &histories() const {
__declspec(dllexport) [[nodiscard]] Stickers &stickers() const {
__declspec(dllexport) [[nodiscard]] Reactions &reactions() const {
__declspec(dllexport) [[nodiscard]] EmojiStatuses &emojiStatuses() const {
__declspec(dllexport) [[nodiscard]] ForumIcons &forumIcons() const {
__declspec(dllexport) [[nodiscard]] NotifySettings &notifySettings() const {
__declspec(dllexport) [[nodiscard]] CustomEmojiManager &customEmojiManager() const {
__declspec(dllexport) [[nodiscard]] Stories &stories() const {
__declspec(dllexport) [[nodiscard]] SavedMusic &savedMusic() const {
__declspec(dllexport) [[nodiscard]] SavedMessages &savedMessages() const {
__declspec(dllexport) [[nodiscard]] Chatbots &chatbots() const {
__declspec(dllexport) [[nodiscard]] BusinessInfo &businessInfo() const {
__declspec(dllexport) [[nodiscard]] MsgId nextNonHistoryEntryId() {
__declspec(dllexport) [[nodiscard]] not_null<History*> history(PeerId peerId);
__declspec(dllexport) [[nodiscard]] History *historyLoaded(PeerId peerId) const;
__declspec(dllexport) [[nodiscard]] not_null<History*> history(UserId userId) = delete;
__declspec(dllexport) [[nodiscard]] History *historyLoaded(UserId userId) const = delete;
__declspec(dllexport) [[nodiscard]] not_null<History*> history(not_null<const PeerData*> peer);
__declspec(dllexport) [[nodiscard]] History *historyLoaded(const PeerData *peer);
```

### data_user.h (84)

`Telegram/SourceFiles/data/data_user.h`

```cpp
__declspec(dllexport) void setPhoto(const MTPUserProfilePhoto &photo);
__declspec(dllexport) void setName( const QString &newFirstName, const QString &newLastName, const QString &newPhoneName, const QString &newUsername);
__declspec(dllexport) void setUsernames(const Data::Usernames &newUsernames);
__declspec(dllexport) void setUsername(const QString &username);
__declspec(dllexport) void setPhone(const QString &newPhone);
__declspec(dllexport) void setBotInfoVersion(int version);
__declspec(dllexport) void setBotInfo(const MTPBotInfo &info);
__declspec(dllexport) void setNameOrPhone(const QString &newNameOrPhone);
__declspec(dllexport) void madeAction(TimeId when); // pseudo-online
__declspec(dllexport) uint64 accessHash() const {
__declspec(dllexport) void setAccessHash(uint64 accessHash);
__declspec(dllexport) auto flags() const {
__declspec(dllexport) auto flagsValue() const {
__declspec(dllexport) void setFlags(UserDataFlags which);
__declspec(dllexport) void addFlags(UserDataFlags which);
__declspec(dllexport) void removeFlags(UserDataFlags which);
__declspec(dllexport) [[nodiscard]] bool isVerified() const;
__declspec(dllexport) [[nodiscard]] bool isScam() const;
__declspec(dllexport) [[nodiscard]] bool isFake() const;
__declspec(dllexport) [[nodiscard]] bool isPremium() const;
__declspec(dllexport) [[nodiscard]] bool isBotInlineGeo() const;
__declspec(dllexport) [[nodiscard]] bool isBot() const;
__declspec(dllexport) [[nodiscard]] bool isSupport() const;
__declspec(dllexport) [[nodiscard]] bool isInaccessible() const;
__declspec(dllexport) [[nodiscard]] bool applyMinPhoto() const;
__declspec(dllexport) [[nodiscard]] bool hasPersonalPhoto() const;
__declspec(dllexport) [[nodiscard]] bool hasStoriesHidden() const;
__declspec(dllexport) [[nodiscard]] bool hasRequirePremiumToWrite() const;
__declspec(dllexport) [[nodiscard]] bool hasStarsPerMessage() const;
__declspec(dllexport) [[nodiscard]] bool requiresPremiumToWrite() const;
__declspec(dllexport) [[nodiscard]] bool messageMoneyRestrictionsKnown() const;
__declspec(dllexport) [[nodiscard]] bool canSendIgnoreMoneyRestrictions() const;
__declspec(dllexport) [[nodiscard]] bool readDatesPrivate() const;
__declspec(dllexport) [[nodiscard]] bool allowsForwarding() const;
__declspec(dllexport) [[nodiscard]] bool isAyuNoForwards() const;
__declspec(dllexport) void setNoForwardsFlags(bool myEnabled, bool peerEnabled);
__declspec(dllexport) void setStoriesCorrespondent(bool is);
__declspec(dllexport) [[nodiscard]] bool storiesCorrespondent() const;
__declspec(dllexport) void setStarsPerMessage(int stars);
__declspec(dllexport) [[nodiscard]] int starsPerMessage() const;
__declspec(dllexport) void setStarsRating(Data::StarsRating value);
__declspec(dllexport) [[nodiscard]] Data::StarsRating starsRating() const;
__declspec(dllexport) [[nodiscard]] bool canShareThisContact() const;
__declspec(dllexport) [[nodiscard]] bool canAddContact() const;
__declspec(dllexport) [[nodiscard]] bool canShareThisContactFast() const;
__declspec(dllexport) [[nodiscard]] const QString &phone() const;
__declspec(dllexport) [[nodiscard]] QString username() const;
__declspec(dllexport) [[nodiscard]] QString editableUsername() const;
__declspec(dllexport) [[nodiscard]] const std::vector<QString> &usernames() const;
__declspec(dllexport) [[nodiscard]] bool isUsernameEditable(QString username) const;
__declspec(dllexport) void setBotVerifyDetails(Ui::BotVerifyDetails details);
__declspec(dllexport) void setBotVerifyDetailsIcon(DocumentId iconId);
__declspec(dllexport) [[nodiscard]] Ui::BotVerifyDetails *botVerifyDetails() const {
__declspec(dllexport) [[nodiscard]] ContactStatus contactStatus() const;
__declspec(dllexport) [[nodiscard]] bool isContact() const;
__declspec(dllexport) void setIsContact(bool is);
__declspec(dllexport) [[nodiscard]] Data::LastseenStatus lastseen() const;
__declspec(dllexport) bool updateLastseen(Data::LastseenStatus value);
__declspec(dllexport) CallsStatus callsStatus() const;
__declspec(dllexport) bool hasCalls() const;
__declspec(dllexport) void setCallsStatus(CallsStatus callsStatus);
__declspec(dllexport) [[nodiscard]] Data::Birthday birthday() const;
__declspec(dllexport) void setBirthday(Data::Birthday value);
__declspec(dllexport) void setBirthday(const tl::conditional<MTPBirthday> &value);
__declspec(dllexport) [[nodiscard]] int commonChatsCount() const;
__declspec(dllexport) void setCommonChatsCount(int count);
__declspec(dllexport) [[nodiscard]] int peerGiftsCount() const;
__declspec(dllexport) void setPeerGiftsCount(int count);
__declspec(dllexport) [[nodiscard]] bool hasPrivateForwardName() const;
__declspec(dllexport) [[nodiscard]] QString privateForwardName() const;
__declspec(dllexport) void setPrivateForwardName(const QString &name);
__declspec(dllexport) [[nodiscard]] bool hasActiveStories() const;
__declspec(dllexport) [[nodiscard]] bool hasUnreadStories() const;
__declspec(dllexport) [[nodiscard]] bool hasActiveVideoStream() const;
__declspec(dllexport) void setStoriesState(StoriesState state);
__declspec(dllexport) [[nodiscard]] const Data::BusinessDetails &businessDetails() const;
__declspec(dllexport) void setBusinessDetails(Data::BusinessDetails details);
__declspec(dllexport) void setStarRefProgram(StarRefProgram program);
__declspec(dllexport) [[nodiscard]] ChannelId personalChannelId() const;
__declspec(dllexport) [[nodiscard]] MsgId personalChannelMessageId() const;
__declspec(dllexport) void setPersonalChannel(ChannelId channelId, MsgId messageId);
__declspec(dllexport) [[nodiscard]] Api::DisallowedGiftTypes disallowedGiftTypes() const {
__declspec(dllexport) void setDisallowedGiftTypes(Api::DisallowedGiftTypes types);
__declspec(dllexport) void setNote(const TextWithEntities &note);
```

### history_item.h (1)

`Telegram/SourceFiles/history/history_item.h`

```cpp
class __declspec(dllexport) HistoryItem final : public RuntimeComposer<HistoryItem>
```

### main_account.h (1)

`Telegram/SourceFiles/main/main_account.h`

```cpp
class __declspec(dllexport) Account final : public base::has_weak_ptr
```

### main_session.h (1)

`Telegram/SourceFiles/main/main_session.h`

```cpp
class __declspec(dllexport) Session final : public base::has_weak_ptr
```

### mtp_instance.h (7)

`Telegram/SourceFiles/mtproto/mtp_instance.h`

```cpp
__declspec(dllexport) [[nodiscard]] int GetNextRequestId();
__declspec(dllexport) mtpRequestId send( const Request &request, ResponseHandler &&callbacks = {},
__declspec(dllexport) mtpRequestId sendReq( const Request &request_us, ResponseHandler &&callbacks = {},
__declspec(dllexport) mtpRequestId send( const Request &request, DoneHandler &&onDone, FailHandler &&onFail = nullptr, ShiftedDcId shiftedDcId = 0, crl::time msCanWait = 0, mtpRequestId afterRequestId = 0, mtpRequestId overrideRequestId = 0) {
__declspec(dllexport) mtpRequestId sendProtocolMessage( ShiftedDcId shiftedDcId, const Request &request) {
__declspec(dllexport) void sendSerialized( mtpRequestId requestId, details::SerializedRequest &&request, ResponseHandler &&callbacks, ShiftedDcId shiftedDcId, crl::time msCanWait, mtpRequestId afterRequestId) {
__declspec(dllexport) void sendRequest(mtpRequestId requestId, details::SerializedRequest &&request, ResponseHandler &&callbacks, ShiftedDcId shiftedDcId, crl::time msCanWait, bool needsLayer, mtpRequestId afterRequestId);
```

### sender.h (1)

`Telegram/SourceFiles/mtproto/sender.h`

```cpp
__declspec(dllexport) Instance *instancePtr() const { return _instance; }
```

## Class-level exports

These files are tracked separately because HEAD uses class-level exports for AyuSectionBuilder, PeerId, PseudoPopup, BuildHelper, or SectionBuilder. Individual method signatures may have changed.

- `Telegram/SourceFiles/ayu/ui/settings/ayu_builder.h` (1 lines in the source diff)
- `Telegram/SourceFiles/data/data_peer_id.h` (1 lines in the source diff)
- `Telegram/SourceFiles/plengine/helpers/PseudoPopup.h` (30 lines in the source diff)
- `Telegram/SourceFiles/settings/settings_builder.h` (21 lines in the source diff)

## Follow-up audit

The 320 declarations are source-level removals in the top-level repository. No additional removed literal dllexport declarations were found outside Telegram/SourceFiles. The changed lib_ui, lib_webrtc and cmake submodule revisions removed no PLE export declarations. lib_ui and lib_webrtc added PLE_UI_EXPORT and PLE_WEBRTC_EXPORT annotations.

Seven names in the list are absent from their respective committed HEAD headers, and their declarations are present in the working tree.

- ApiWrap::clearWebPageRequests
- UserData::canAddContact
- UserData::hasPrivateForwardName
- UserData::privateForwardName
- UserData::setPrivateForwardName
- MTP::Instance::sendReq
- MTP::Sender::instancePtr

The current out/MinSizeRel/AyuGram.exe exports six of those names. No named sendReq symbol was found. The source declares sendReq as a function template, so the declaration alone does not establish a callable PE export.

The current executable exports sendMessage and finishForwarding under their new signatures. The old decorated names cannot be recovered by adding dllexport to the new signatures.

Updated upstream dependencies also have their own API changes, including Hunspell and KCoreAddons. Those dependency annotations are outside the count of PLE declarations.
