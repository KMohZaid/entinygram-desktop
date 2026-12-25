# entinyGram desktop features

open **settings → entinyGram** to find the fork’s controls. see the [readme](README.md) for a shorter overview.

## entinyGram additions

- native Linux desktop integration with its own app ID (`dev.entaytion.entinygram`), icons, global menu branding and isolated data directory (`~/.local/share/entinyGram/`), co-installable alongside official Telegram Desktop
- remove location, camera and date tags from outgoing jpeg, png, webp, mp4 and mov copies, including documents, off by default
- merge consecutive text messages within two minutes or choose send separately from the send menu, off by default
- review offline scan findings before saving local script packages and explicitly accept high risks. Desktop plugins are off by default and scripts never run in the app
- load custom TTF, OTF and TTC files for the app font and separately for the monospace font, including variable fonts with automatic `wght`, `wdth`, `opsz`, `ital` and `slnt` axis mapping, off by default
- show the percentage and amount transferred on ordinary photos, videos and GIFs when the full transfer is active and the label fits; off by default
- show the sender’s avatar next to visible previews from other people in ordinary groups, off by default
- evaluate explicit formulas in plain new messages and captions on-device, e.g. `=2+2*3` becomes `2+2*3 = 8`; invalid or formatted input stays unchanged, off by default
- show the country under a visible phone number when Telegram’s numbering data identifies it, with a separate anonymous label for +888; unknown and hidden numbers keep the stock label, off by default
- add available forward, reply and sender boost counts, media order and processing flags to details for ordinary messages, off by default

- stop automatic playback separately for music and for voice and round video messages, both off by default; explicit music repeat still works
- keep the display awake while recording a voice or round video message, off by default

- keep cached attachments with archived chats that the account lost access to
- record observed presence updates for selected contacts and show them in an encrypted local log
- send one unedited photo as a WebP sticker from the attachment menu
- save AI provider profiles and task assignments in the encrypted account vault

- edit an editable channel post from its side button
- apply the message font size adjustment to the input field in new chats and threads
- clear the current account’s media cache from the main menu after confirmation
- remember when the device observes a read receipt and show it in outgoing message details
- add regex cleanup rules for individual chats alongside account-wide rules
- choose a temporary typing status in the active forum topic
- show when Ghost Mode affects a chat in its row and header
- translate the main caption in the attachment dialog, from its menu or when sending
- review or revoke consent for external HTTP translation
- disable mirroring for round video previews and recordings

- choose a temporary typing, recording or upload status from the active chat menu
- send photos or documents from a link preview to another chat
- resend view-once media from the cache or a recorded copy in Downloads and preserve voice and round video formats
- bookmark messages in an encrypted list for each account
- override the device model, system version and app version sent at connection setup after restarting

- open and copy message details as JSON
- forward allowed text from protected messages from the main chat menu when protected forwarding is enabled
- select all loaded messages in chats and replies when the selection limit is off
- hide the message Send As button without changing the selected sender
- show a no-quote forward button in message selection when there is room
- find and replace draft text or toggle the link preview from the input menu
- browse dated release notes and read Russian release notes when available
- copy and open direct links to entinyGram settings
- reorder or hide your personal channel, birthday, account ID and estimated registration date with the other profile rows
- show optional developer badges on profiles listed in the bundled Android registry
- add a restart action to the main menu
- save a proxy from a link without connecting to it

- remember playback positions for audio and video from ten seconds, off by default
- pause playback after 15, 30 or 60 minutes or stop after the current track from the player’s right-click menu, off by default
- boost quiet voice recordings with an adaptive gain setting, off by default
- opt into faster file uploads with a larger upload window
- reorder chat actions independently of whether they are grouped in the entinyGram submenu, off by default
- use compact GIF previews in chats, applied after restart
- hide the background fill and decorative pattern inside replies, off by default
- round the corners of ordinary stickers, off by default
- choose the stock sticker size from entinyGram settings, applied after restart
- translate a message via the configurable side button
- hide messages from blocked users in groups, off by default

- choose the size of message text and media captions independently of interface scaling, applied after restart
- hide the join and notification buttons at the bottom of broadcast channels and use the three-dot menu for those actions, off by default
- choose Google Translate for messages, ordinary chat auto-translation and outgoing drafts. Telegram remains the default and handles protected chat auto-translation

- grouped settings navigation, search scoped to entinyGram and an in-app What’s New page for desktop release notes when available

- bundled Overused Grotesk and settings sections ordered like entinyGram for Android
- settings rows styled like entinyGram for Android: a short description under each switch, section rows with icon, description and arrow, and Ghost mode as an expandable row with a count of enabled options

- translate the draft or selected text from the input menu and apply it after previewing, off by default

- translate outgoing text into a separate target language before sending, off by default
- choose and reset the outgoing translation language per chat, off by default and separate from incoming translation
- use an optional personal glossary for ordinary outgoing translations, with a preview before sending matches, off by default
- preview, import and remove a local JSON glossary plugin for the current account; personal terms take priority and scripts are not supported
- review, save, select and remove local inuGram Desktop packages per account without running scripts

- cut regex matches and strip stacked combining marks in displayed messages and captions, off by default

- save a local contact change log and keep previously received country, registration and change dates, off by default

- preserve downloaded attachments from deleted messages and save them again from the encrypted archive, off by default
- search archived messages and edits across chats, set retention and attachment limits, and export permitted records to JSON

- keep a readable copy of already loaded messages when access to a group or channel is revoked, off by default

- keep additional reactions to regular messages on this device up to the Premium reaction count, off by default

- set local display names, bios and profile emoji badges for people, groups and channels, off by default

- keep additional favorite GIFs and stickers on this device, off by default

- send a cached MP4 GIF as regular video when a group bans GIFs and allows video, off by default

- forward text from protected chats as a new message to a supported chat, off by default

- send Premium emoji as local emoji links in messages and supported captions, off by default

- local Premium can set a personal emoji status on this device and keep folder tags enabled if Telegram declines the change

- choose whether the share button forwards, forwards without attribution, saves to Saved Messages, copies text, opens message details or deletes

- optional roomier chat list based on the Android chat row layout

- reorder or hide phone, bio and username on your own profile, off by default

- optionally save a copy of downloaded view-once media to Downloads when leaving the viewer or when voice or round video playback stops

- optional aggressive proxy rotation can try the next proxy before availability checks finish

- choose whether global ghost mode applies to private chats, groups and channels

- search a chat’s deleted-message archive by text, sender or attachment name, browse older entries and delete individual records

- override read receipts and typing per chat through the chat and profile menus, off by default
- save a new proxy without connecting to it, off by default
- hide a chat's pinned bar until you show it again, off by default
- mark mutual contacts with a clickable icon in contacts and optionally in member lists, off by default
- open a known user's profile from a numeric ID in a message or a `tg://user?id=` link, off by default
- jump from a channel's comments to the original post in the discussion group, off by default
- save selected photos, videos and files from shared media and media search, off by default
- hide the Premium offer in the caption-limit dialog and Premium emoji-pack unlock buttons, off by default
- use the message date in saved photo and file names, including files with an original name, off by default
- choose a preset or custom mention separator and optionally apply it to bots, off by default
- hide online dots immediately in frequent chats and the main chat list
- keep all unread chats above read chats, including muted chats, and optionally sort unread chats by name, off by default
- underline added words and strike removed words in edit history, off by default
- fork settings grouped by chats, home, profile and accounts, media, privacy, appearance, network and app management
- download a sticker pack as a ZIP with its original files and an emoji index, off by default
- forward all forwardable messages from a chat and select all loaded items from the shared media selection menu, off by default
- warn before adding a ninth or later account, off by default
- allow up to 16 accounts without a Premium requirement, off by default
- remove the message selection cap in shared media and global media search, off by default
- compact edit indicator that shows a pencil beside the send time on edited messages, off by default
- show file sizes on chat photos, including during upload, and beside the duration on ordinary downloaded voice messages when there is room, off by default
- show the wallet when the app configuration marks it unavailable, off by default

- entinyGram name, logo, icons and a minimal intro screen
- entinyGram texts follow the app language in Ukrainian and Russian
- red Material 3 dark, light and AMOLED themes, a red classic theme and chat pattern, AMOLED by default on a new install and in place of the green built-in night theme, based on the [MaterialGram](https://github.com/kukuruzka165/materialgram) themes by kukuruzka165
- entinyGram settings section right under the profile, with the updates channel, source code and support links
- hide clutter settings, all off by default: sponsored messages, the similar channels card, the gift button in the message field, the share button next to messages, the stories bar, Premium offer and expiring Premium reminder, birthday, gift auction and custom server suggestions above the chat list, and Premium badges with emoji statuses
- chats and messages settings, all off by default: seconds in message time, full numbers for views, replies and reactions, opening links without confirmation except suspicious ones, no greeting sticker in empty chats, no link previews attached to messages, stopping after the current track or voice message, unmuted unread chats kept on top and IDs in profiles
- ghost mode, off by default, with separate switches for read receipts, played voice and video messages, story views, post views, typing and upload progress, and online status
- protected content, off by default: copy and save from chats with copying disabled, and allow screenshots in the media viewer
- hide reactions under messages and the reaction badge in the chat list, both off by default; Saved Messages tags stay visible
- show spoilers directly, off by default: text and media spoilers in chat messages, replies, shared media and media viewer captions open without a click, view-once, sensitive and paid media stay covered
- hide last message preview, off by default: chat list and search previews are shown under a spoiler without media thumbnails
- confirm before sending stickers and GIFs, preview voice and video messages before sending, separate switches, all off by default
- ghost mode can send messages without sound, Saved Messages excluded, off by default
- sign up without notifying your contacts, a switch in the settings of the login screen, off by default
- hide the sponsor chat pinned by MTProto proxies and the business bot panel above chats, both off by default
- skip the rating prompt shown after a call, off by default
- hide gifts, off by default: gift buttons and menu entries in profiles and chats, gifts around the avatar and the gifts tab in profiles
- hide gift messages in chats (stars gifts, Premium, Stars and TON gifts and gift offers), off by default and applied after a restart
- hide profile decorations, each off by default: the Stars rating, colorful and collectible profile backgrounds and their pattern icons
- hide online dots in the chat list, off by default
- datacenter number next to the ID in profiles, taken from the profile photo, off by default and shown together with profile IDs
- move the silent broadcast bell from the message field of channels to the chat menu, off by default
- group ghost mode overrides, deleted messages and local names in the entinyGram chat submenu, off by default
- disable setting reactions by double click, from the message menu, the hover button and reaction chips, off by default; clicking your own reaction chip still removes it, Saved Messages tags still work, and the paid reaction details box does not open
- right click the reactions jump button to mark all reactions as read at once, without the confirmation menu, off by default
- hide a message from the message menu until you leave the chat, off by default; nothing is deleted
- mark mutual contacts in the status line of their profile, off by default
- keep and save view-once and self-destructing photos, videos, voice and video messages you receive, in protected content, off by default; kept only while the app runs and may disappear earlier if the server updates the message, so save them early
- avatars with stories open the chat, profile or photo instead of the stories, off by default
- estimated registration month in user profiles, worked out from the user id, off by default
- hide the post story entry in menus and the add story button on my profile, off by default
- hide video chat and live stream buttons in profiles and the entries that start or schedule one, joining stays available in chats, off by default
- hide the similar channels and bots tab in profiles, off by default
- hide the public service announcement chat in the chat list, off by default
- hide locked Premium stickers in the sticker panel on accounts without Premium, off by default
- hide verification badges given by third party organizations, the official verified check stays, off by default
- open kept view-once media without marking it as viewed, so the sender is not told, off by default and shown together with keeping view-once media; turn it off and open the media again to mark it
- save any story from the story viewer, protected ones included and without Premium, off by default; live stories stay excluded
- quote the text of a message from a protected chat in another chat, as the chat name in bold and the text in a blockquote placed in that chat's message field for you to send, off by default
- keep messages deleted on the server, including from your other devices, marked with a wastebasket next to the time; their text and file names are saved encrypted on this computer and listed under Deleted messages in the chat menu, off by default
- remember previous text versions of edited messages, saved encrypted on this computer, and show them from the message menu, off by default
- ask before opening an unread story while ghost mode is not hiding story views, off by default; stories the viewer moves to on its own are not asked about
- ghost mode can mark a chat as read for the other side when you send a message there, off by default; forum topics, comment threads and forwarding through the share box are not covered
- remove known tracking parameters such as utm, fbclid and gclid from web links when they are opened, off by default; copied and sent links are left unchanged
- ask before setting a reaction in a group you have not joined, off by default; channel posts are not asked about
- hide the AI tools button in message and caption fields, off by default
- hide the empty paid reaction button under posts that have other reactions, off by default; paid reactions already given stay visible and the reaction picker is unchanged
- hide uninstalled trending emoji packs from the emoji panel, updates immediately and is off by default
- hide trending sticker packs in the sticker picker and sticker settings, off by default
- hide the call button in the header of one-to-one chats, off by default
- streamer mode, off by default: main windows, the media viewer and the app's own notifications are hidden from screen capture; calls, picture in picture and system notifications are not covered
- show notifications without delay, off by default
- keep message drafts from being uploaded to the cloud, off by default; clearing a draft is still synced, article drafts require confirmation before saving to the cloud, and drafts from other devices still arrive
- hide the bot menu button in the message field, off by default
- disable per-chat themes and wallpapers, off by default
- hide unread counters on chat folders, off by default
- add a chat to an existing folder from its three-dot menu, off by default
- hide hashtag suggestions in the message field, off by default
- hide the stories tab in profiles, off by default
- translate whole chats without Premium, off by default; the server may still limit it
- show sensitive media without the cover, off by default; reopen the chat to apply
- message details in the message menu, off by default: message, chat, sender, dates, views, album and file information, copyable
- hide reaction animations, off by default: a reaction added to a message appears at once, without the flying emoji or the burst effect; story and group call reactions and message effects still animate
- switch chat date labels to the Persian or Islamic civil calendar after restarting; the Telegram calendar is the default
- change the size of the time and counters on plain text messages after restarting; the stock size is the default
- show the edit time instead of the send time on edited messages, off by default; the send time moves to the message menu, and forwarded messages that show their forward date keep it
- show when the original message was sent in the "Forwarded from" header, off by default; not shown in Saved Messages, on forwarded stories or on public service announcements, and a very long sender name can cut it off
- hide the article editor button shown in the message field for long messages, off by default; the keyboard shortcut, the attach menu entry, the paste offer and saved article drafts still open the editor
- show the display name instead of the phone number in the chat header, off by default
- show the linked channel in a discussion group's profile, off by default: the name only, for a public channel or one you have joined; reopen the profile after changing the setting
- find an already known user or chat by typing its numeric id into the chat search, off by default
- create new groups as supergroups right away, off by default: a global setting, members are added after the group is created and there is no description or invite link step
- a button in the jump to date calendar that goes to the start of the chat, off by default
- return to the reading position with the down button after clicking the pinned message bar, off by default; works when the pinned message is above, and an earlier reply return is kept
- save stickers from the sticker panel menu, off by default
- show all recent stickers available from telegram, off by default
- allow wider text-only message bubbles after restarting the app, off by default
- open profiles by clicking avatars in the chat list, off by default; wide chat list only; the archive, Saved Messages, forums, communities and direct messages of your channels are unchanged
- a proxy settings menu item that deletes unavailable proxies except the selected one, off by default; they can be restored while the box stays open
- ghost mode switch in the main menu, off by default
- reorder and hide main menu items: drag to move, switch off to hide, with a reset button
- reorder and hide rows of the settings page the same way; settings search still lists hidden rows unless the whole Premium or help group is hidden
- edit the text of any message locally, visible only to you and kept after a restart, with a reset in the message menu, off by default
- remember the last seen time of people who later hide it, from what was visible to you, saved encrypted on this computer, off by default
- a report window after a crash with the log to copy or open, and an optional automatic restart, both off by default; nothing is sent anywhere
- shadow ban: hide messages from selected users, bots and channels across groups, comments and notifications without blocking them on Telegram, stored encrypted per account, off by default
- hidden forum topics: hide selected topics locally in the forum topic list, tabs and side panel and restore one or all from Hidden topics, stored encrypted per account and forum, off by default
