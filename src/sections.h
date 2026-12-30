#pragma once

#include "history/view/history_view_chat_section.h"
#include "history/view/controls/history_view_compose_controls.h"

// Select members by declaration in the matching Telegram headers. The new
// section has no public accessor for its composer or the loaded list slice.
namespace Sections {
using Root = Window::AbstractSectionWidget;
using Modern = HistoryView::ChatWidget;
using List = HistoryView::ListWidget;

template <class Tag, typename Tag::Type Member>
struct Access {
    friend constexpr typename Tag::Type member(Tag) { return Member; }
};
struct Composer {
    using Type = std::unique_ptr<HistoryView::ComposeControls> Modern::*;
    friend constexpr Type member(Composer);
};
struct Messages {
    using Type = QPointer<List> Modern::*;
    friend constexpr Type member(Messages);
};
struct Items {
    using Type = std::vector<not_null<HistoryView::Element*>> List::*;
    friend constexpr Type member(Items);
};
struct ItemsTop {
    using Type = int List::*;
    friend constexpr Type member(ItemsTop);
};
struct ContextMenu {
    using Type = base::unique_qptr<Ui::PopupMenu> List::*;
    friend constexpr Type member(ContextMenu);
};
struct PointedItem {
    using Type = HistoryItem *List::*;
    friend constexpr Type member(PointedItem);
};
struct PointedView {
    using Type = HistoryView::Element *List::*;
    friend constexpr Type member(PointedView);
};
struct PointedAvatar {
    using Type = FullMsgId List::*;
    friend constexpr Type member(PointedAvatar);
};
template struct Access<ContextMenu, &List::_menu>;
template struct Access<PointedItem, &List::_overItemExact>;
template struct Access<PointedView, &List::_overElement>;
template struct Access<PointedAvatar, &List::_overSenderUserpicItemId>;
inline HistoryItem *contextItem(List *list,Ui::PopupMenu *menu){
    if(!list || (list->*member(ContextMenu{})).get()!=menu || (list->*member(PointedAvatar{})))return nullptr;
    if(auto item=list->*member(PointedItem{}))return item;
    auto view=list->*member(PointedView{});
    return view?view->data().get():nullptr;
}
template struct Access<Composer, &Modern::_composeControls>;
template struct Access<Messages, &Modern::_inner>;
template struct Access<Items, &List::_items>;
template struct Access<ItemsTop, &List::_itemsTop>;

inline auto controls(Modern *chat) {
    return (chat->*member(Composer{})).get();
}
inline auto list(Modern *chat) {
    return (chat->*member(Messages{})).data();
}
inline const auto &items(List *list) {
    return list->*member(Items{});
}
inline int top(List *list) {
    return list->*member(ItemsTop{});
}
// This overload accepts encoded bytes and a per-message compression choice.
// The public single-argument overload would reuse the last checkbox state.
template <class Widget> struct Attachment {
    using Type=bool (Widget::*)(QImage&&,QByteArray&&,std::optional<bool>,const QString&);
    friend constexpr Type member(Attachment);
};
template struct Access<Attachment<Modern>, &Modern::confirmSendingFiles>;
template struct Access<Attachment<HistoryWidget>, &HistoryWidget::confirmSendingFiles>;
template <class Widget>
bool attach(Widget *chat,QImage image,QByteArray bytes,bool asPhoto){
    return (chat->*member(Attachment<Widget>{}))(std::move(image),std::move(bytes),asPhoto,QString());
}
} // namespace Sections
