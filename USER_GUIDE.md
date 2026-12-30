# NovelKite User Guide

Welcome to **NovelKite**, the reading software on your e-reader (based on CrossPoint Reader). This guide explains your reader's buttons, its screens and settings, and its reading features.

- [NovelKite User Guide](#novelkite-user-guide)
  - [1. Your Reader](#1-your-reader)
    - [Buttons on the X3, X4 and X4 Classic](#buttons-on-the-x3-x4-and-x4-classic)
    - [Buttons and Touch Screen on the X4 Pro](#buttons-and-touch-screen-on-the-x4-pro)
    - [Charging](#charging)
    - [Taking a Screenshot](#taking-a-screenshot)
    - [Control Center and Frontlight](#control-center-and-frontlight)
  - [2. Power \& Startup](#2-power--startup)
    - [Power On / Off](#power-on--off)
    - [First Launch](#first-launch)
  - [3. Screens](#3-screens)
    - [3.1 Home Screen](#31-home-screen)
    - [3.1.1 Reading Stats](#311-reading-stats)
    - [3.2 Reading Mode](#32-reading-mode)
    - [3.3 Files \& Photos Screen](#33-files--photos-screen)
    - [3.4 Library Screen](#34-library-screen)
      - [3.4.1 Shelves and Read Status](#341-shelves-and-read-status)
    - [3.5 Send Files over Wi-Fi Screen](#35-send-files-over-wi-fi-screen)
    - [3.6 Settings](#36-settings)
      - [3.6.1 Display](#361-display)
      - [3.6.2 Reader](#362-reader)
      - [3.6.3 Controls](#363-controls)
      - [3.6.4 System](#364-system)
      - [3.6.5 OPDS Servers (Multiple Libraries)](#365-opds-servers-multiple-libraries)
      - [3.6.6 Web Settings (Wi-Fi + OPDS)](#366-web-settings-wi-fi--opds)
    - [3.7 Sleep Screen](#37-sleep-screen)
      - [Cover settings](#cover-settings)
      - [Custom images](#custom-images)
      - [Transparent overlay images](#transparent-overlay-images)
    - [3.8 Custom Fonts (SD Card)](#38-custom-fonts-sd-card)
  - [4. Reading Mode](#4-reading-mode)
    - [Page Turning](#page-turning)
    - [Chapter Navigation](#chapter-navigation)
    - [Auto Page Turn](#auto-page-turn)
    - [Tilt Page Turn (X3 only)](#tilt-page-turn-x3-only)
    - [Links and footnotes](#links-and-footnotes)
    - [Dictionary Lookup](#dictionary-lookup)
    - [System Navigation](#system-navigation)
    - [Supported Languages](#supported-languages)
  - [5. Reader Menu](#5-reader-menu)
    - [5.1 Chapter Selection](#51-chapter-selection)
    - [5.2 Bookmarks](#52-bookmarks)
    - [5.3 Clippings and Highlights](#53-clippings-and-highlights)
    - [5.4 Search in Book](#54-search-in-book)
    - [5.5 Word Panel](#55-word-panel)
  - [6. Advanced: Calibre and Reading Progress Sync](#6-advanced-calibre-and-reading-progress-sync)
    - [6.1 Calibre Wireless Transfers](#61-calibre-wireless-transfers)
      - [Installing the Plugin in Calibre](#installing-the-plugin-in-calibre)
      - [Configuring the CrossPoint Plugin in Calibre](#configuring-the-crosspoint-plugin-in-calibre)
      - [Uploading Books](#uploading-books)
      - [Removing a Book](#removing-a-book)
    - [6.2 Reading Progress Sync (CrossPoint Sync)](#62-reading-progress-sync-crosspoint-sync)
      - [Option A: CrossPoint Sync Server (`sync.crosspointreader.com`, default)](#option-a-crosspoint-sync-server-synccrosspointreadercom-default)
      - [Option B: Legacy Public KOReader Server (`sync.koreader.rocks`)](#option-b-legacy-public-koreader-server-synckoreaderrocks)
      - [Option C: Self-Hosted Server (Docker Compose)](#option-c-self-hosted-server-docker-compose)
      - [Syncing While Reading](#syncing-while-reading)
  - [7. Current Limitations \& Roadmap](#7-current-limitations--roadmap)
  - [8. Troubleshooting and Help](#8-troubleshooting-and-help)
    - [Forgotten passcode](#forgotten-passcode)

## 1. Your Reader

NovelKite runs on four Xteink readers: the **X3**, the **X4**, the **X4 Classic** and the **X4 Pro**. Their buttons differ, so find yours below. New to NovelKite? The short [Quick Start](https://novelkite.com/quick-start/) covers your first day.

### Buttons on the X3, X4 and X4 Classic

| Button | Where | What it does |
| --- | --- | --- |
| **Power** | Side | Hold for half a second to turn the reader on, or to put it to sleep. |
| **Left** and **Right** | Below the screen | Move through menus. In a book, turn the page. |
| **Confirm** | Below the screen | Open what's selected. In a book, open the [Reader Menu](#5-reader-menu). |
| **Back** | Below the screen | Go back one step. In a book, go to Home. |
| **Side Up** and **Side Down** | Side | The page buttons: turn pages, and move through lists. |

The labels at the bottom of the screen always show what each button below the screen does right now. The X3 has a small **Reset** button at the top of its left side, and the X4 has one on its right side. You can change what the buttons do in **[Controls Settings](#363-controls)**.

### Buttons and Touch Screen on the X4 Pro

The X4 Pro has a touch screen and no buttons below the screen.

| Control | Where | What it does |
| --- | --- | --- |
| **Power** | Side | Hold for half a second to turn the reader on, or to put it to sleep. Double-click it to turn the light on or off. |
| **Touch screen** | | Tap anything to open it, and swipe to scroll. Swipe from the left edge to the right to go back one step. In a book, tap the middle of the page for the [Reader Menu](#5-reader-menu). Swipe down from the top edge for the [Control Center](#control-center-and-frontlight). |
| **Home pad** | Below the screen | Tap to go to Home (in a book, your page is saved). Double-tap to turn the light on or off. Hold it in a book to open the Reader Menu. You can change these in **Settings → Controls → Home button gestures**. |
| **Page buttons** | One on the left side, one on the right side | Turn pages, and move through menus. Where this guide says **Side Up** and **Side Down**, use these. |

Where this guide says to press **Confirm**, tap the item on the X4 Pro; where it says **Back**, swipe from the left edge. Where it says to hold **Confirm**, press and hold the item.

### Charging

All four readers charge through the magnetic charging pins: attach the magnetic charging cable or adapter that came with your reader. They don't take a USB-C cable directly.

### Taking a Screenshot

Press **Power** and the next-page side button (**Side Down**; on the X4 Pro, the next-page button) at the same time. The screenshot is saved in the `screenshots/` folder on the SD card. While reading, you can also press **Confirm** to open the Reader Menu and choose **Take screenshot**.

### Control Center and Frontlight

The X4 Pro has a Control Center and a frontlight with adjustable brightness and warmth. The other readers have no light.

* **Open the panel:** Swipe down from the top edge of the screen, from almost any screen (Home, Files & Photos, Reading Mode, etc.). You can also tap the status bar on Home, Files & Photos, or Settings. Drag the brightness and warmth sliders to adjust the light live, or tap the sun icon to turn it on or off.
* **Quick controls:** The panel has one row of icons: moon for night mode, circular arrows to refresh the screen, an underlined **T** to cycle reading direction, the Settings Controls pointer to turn touch controls while reading on or off, and a button for the Bluetooth page turner (a crossed-out icon means it is off). The **T** rotates with the selected direction. A filled toggle means on; an outlined toggle means off. Turning touch controls off leaves the panel usable, but a tap in the middle of the page no longer opens the Reader Menu; swipe down from the top edge to turn touch controls back on. Turning Bluetooth on reconnects a saved remote; it does not pair a new one.
* **Edge swipes:** On the X4 Pro, with **Settings → Controls → Taps and gestures → Edge Swipes for Light** turned on, slide a finger up or down along the left edge of the screen to change the brightness, and along the right edge to change the warmth where available. Start the slide away from the top and bottom of the screen. The slide works only while reading and while the light is on, and it never turns the light on or off. The setting is off by default.
* **Quick toggle:** Double-click the **Power** button to turn the light on or off instantly, without opening the panel. This is set in **Settings → Controls → Power button → Double click** (**Frontlight** is the default on the X4 Pro).

> [!NOTE]
> Brightness and warmth are not in **[Display Settings](#361-display)**: change them in the swipe-down panel or with the edge swipes above. Double-clicking Power only turns the light on or off.

If the light doesn't come back on after the reader wakes from sleep, check **Restore Light on Wake** in **[Display Settings](#361-display)** (on by default). Turning it off is intentional if you'd rather have the light stay off on wake and switch it on yourself each time — but it's easy to forget you changed it.

---

## 2. Power & Startup

### Power On / Off

To turn the reader on or put it to sleep, **press and hold the Power button for about half a second**. When it sleeps, it shows a picture (see [Sleep Screen](#37-sleep-screen)) and uses almost no battery; press **Power** to wake it right where you left off.
In the **[Controls Settings](#363-controls)** you can make a short press of the Power button put the reader to sleep instead.

If the reader stops responding, take it off the charger and press and hold **Power** for 10 to 20 seconds; on some models this forces a restart. If it stays frozen, press and release the **Reset** button first (on the X3 at the top of the left side, on the X4 on the right side, or a reset pinhole if your reader has one), then press and hold **Power** for a few seconds to start it again.

### First Launch

Upon turning the reader on for the first time, you will be placed on the **[Home](#31-home-screen)** screen. On a card made with the NovelKite setup page, the **NovelKite Quick Start** is the first book on Home, ready to read.

> [!NOTE]
> On later starts, NovelKite reopens the last book you were reading (after the passcode, if Passcode Lock is on).

---

## 3. Screens

### 3.1 Home Screen

The Home screen is the main entry point to the firmware. From here you can navigate to **[Reading Mode](#4-reading-mode)** with the most recently read book, then, in menu order, the **[Library](#34-library-screen)**, **[Files & Photos](#33-files--photos-screen)** (the SD card's folders, books and pictures), **[Send Files over Wi-Fi](#35-send-files-over-wi-fi-screen)**, **[Reading Stats](#311-reading-stats)** and **[Settings](#36-settings)**. When you have saved a book catalog (see [OPDS Servers](#365-opds-servers-multiple-libraries)), **Get Books by NovelKite** is the first item in the menu; it opens your catalog so you can download books.

When a NovelKite update has been found (see **Check for updates** in [Settings](#36-settings)), Home shows **NovelKite update ready** once after you wake the reader: choose **Install now** to install it, or **Later** to keep reading.

If the settings from the setup page didn't finish copying to the card (usually because the card was taken out of the computer without ejecting it), Home shows **Setup didn't finish** once. Run the setup page again, and eject the card before taking it out.

If the reader's saved Wi-Fi refused its password, Home shows **Check Wi-Fi password** next to the clock instead of the weather, until it joins again or you forget that network. On the Wi-Fi screen, choose the network and type the password again, or run the setup page again.

When saved reading progress is available, NovelKite Classic and NovelKite Tiles show the percentage and a progress bar below the book title and author.

**Weather:** Home can show today's weather next to the clock, for example "62° Partly cloudy · 63°/48°" (now, then today's high and low; on a narrow screen the condition word is left out). Type your city or ZIP code under **Weather** on the [Send Files over Wi-Fi](#35-send-files-over-wi-fi-screen) web page's **Settings**, and choose °F or °C. Outside the US, add your country to a postcode (for example "10115 Germany"). The forecast updates on the way into sleep, over your saved Wi-Fi, when it is more than three hours old and the battery is at 20% or more; it needs the reader's clock to be set. After a failed update the reader waits three hours before trying again, and if the place cannot be found it shows "Weather: place not found" next to the clock and stops trying until you change it. After you change the place or units, the weather appears once the reader has next gone to sleep on Wi-Fi. On a reader with a clock chip (X4 Pro, X4 Classic), the first time it is turned on after setup it joins your saved Wi-Fi behind the start-up screen to set its clock and get the first forecast, so Home opens with both. After that it sets its clock from the internet again at most once a day, the next time it joins Wi-Fi, so a clock that was set wrong puts itself right. When the forecast is older than three hours, Home shows only today's conditions, high and low, and it hides the weather when the saved forecast no longer covers today. NovelKite's server looks up the place you typed and gets the forecast from MET Norway (weather data © MET Norway, CC BY 4.0; place search © OpenStreetMap contributors). Leave the place empty to turn the weather off.

**Calendar:** When the card has your NovelKite account (the **Get Books by NovelKite** catalog with its sign-in) and you have pasted your calendar's private link on your account page at app.novelkite.com, the top of Home's menu shows your next event, for example "Next: 3:00 PM Dentist", "Now: Dentist" while it is happening, or "Tomorrow 9:00 AM Standup". Choose it to see today's and tomorrow's events, with all-day events marked **All day**. All-day events alone don't make a Home item. The events update on the way into sleep over your saved Wi-Fi: every two hours, and on the first sleep of a new day. The calendar needs the reader's clock to be set, and the Cover Grid theme doesn't show it.

### 3.1.1 Reading Stats

**Reading Stats** on the Home screen shows how much you read: time and pages today, in the last 7 days, in the last 30 days and in total; books finished; your reading streak (days in a row with at least a minute of reading) and best streak; your speed in pages per hour and in words per minute; and, for the book you opened last, the time spent in it and an estimate of the time left at your pace.

Reading time counts the time between page turns, up to 3 minutes per page, so a book left open does not count. A reading session counts toward the day it ends. A book counts as finished once, when you reach its end, even if you go back afterwards. Words per minute counts only pages you stayed on for at least 5 seconds and less than 3 minutes, so skimming and pauses don't change it; it appears after 5 minutes of such reading. In Chinese and Japanese books it counts characters, so reading both kinds of books mixes the two into one number. The numbers are kept on the SD card in `/.crosspoint/stats.bin`.

Set **Sleep Screen** to **Reading Stats** to see them each time the reader sleeps: today's reading, your streak, the last 7 days, words per minute, a bar for each of the last 7 days (today in black), and the last book's progress and time left. Like the Reading Stats screen, the day-by-day parts (today, streak, last 7 days and the bars) need the reader's clock to be set.

Today, the last 7 and 30 days and your current streak need the date. Readers with a clock always know it; others learn it when they connect to Wi-Fi. Until then these rows show "-" (your best streak keeps its value), but your totals still count.

Stats start counting from this update. Pages per hour appears after a few minutes of reading, and Time left after you have read a little of the book.

### 3.2 Reading Mode

See [Reading Mode](#4-reading-mode) below for more information.

### 3.3 Files & Photos Screen

The Files & Photos screen acts as a file and folder browser. The full path to the current directory is shown at the top of the screen. File extensions are displayed alongside each filename (turn off **Show File Extensions** in **Settings → System** to give names the full row; files that differ only by extension, such as `book.epub` and `book.xtc`, then look alike), and directories are shown with brackets (e.g. `[folder-name]`). Hidden directories (those beginning with `.`) are shown when **Show Hidden Files** is on. At the top level of the card, the `Books`, `Photos`, `sleep` and `screenshots` folders come first (those the card has), in that order, and `fonts` comes last; everything else is in the usual order between them, and folders inside them use the usual order.

* **Navigate List:** Use **Left** (or **Side Up**), or **Right** (or **Side Down**) to move the selection cursor up and down through folders and books. You can also long-press these buttons to scroll a full page up or down.
* **Open Selection:** Press **Confirm** to open a folder or start reading a selected book. Selecting a `.jpg`/`.jpeg`, `.png` or `.bmp` picture opens the photo viewer. Pictures are scaled to fit the screen (small JPG and PNG pictures are enlarged) and phone photos saved as JPG are turned the right way up. **Left** (or **Side Up**) and **Right** (or **Side Down**), or a swipe on touch devices, show the previous or next picture in the folder.
* **Delete Files or Folders:** Hold and release **Confirm** to delete the selected file or folder. You will be given an option to either confirm or cancel. Multiple files can be selected for deletion in a single operation.
* **Rename or Move:** Files can be renamed or moved to a different folder from within the browse screen.

**Photos from your account:** When the card has your NovelKite account (the **Get Books by NovelKite** catalog with its sign-in), photos you add on your account page at app.novelkite.com come to the reader on the way into sleep over your saved Wi-Fi, about every two hours, when the battery is at 20% or more and the reader's clock is set. Photos with **Sleep screen** ticked go to the `sleep` folder and the others to `Photos`. The first sleep screen photo also changes **Sleep Screen** from NovelKite to **Custom**, once, so it is shown (see [Custom images](#custom-images)). When you rename a photo, switch **Sleep screen**, or delete it on the account page, the reader renames, moves or deletes its copy at a later check. It changes only the files it downloaded. If a file with the same name is already on the card, the photo is saved as, for example, `Beach (2).bmp`. A downloaded photo you delete on the reader is downloaded again; delete it on the account page to remove it for good. Many new photos can take several sleeps to arrive. When it checks for photos or calendar events, the reader also tells your account page its model, NovelKite version and battery level (when it can read it), so the account page can list your readers.

### 3.4 Library Screen

The Library indexes up to 4,096 supported books on the SD card and shows their titles and authors without requiring you to remember their folders. Its first three tabs sort the whole library, and the fourth holds your shelves (see [Shelves and Read Status](#341-shelves-and-read-status)). An arrow beside the active sort tab shows the sort direction:

- **Recent** shows the books you opened most recently (up to ten) at the top, followed by the rest of the library ordered by when each file arrived on the card. Down shows the newest first; up shows the oldest files first, without the opened books on top. With **Hide New Files in Recent** turned on, the tab lists only the books you opened: down shows the most recently opened first, and up shows the least recently opened first. The setting applies only while no search is active; search results include books you have not opened.
- **Title** groups books by the first letter of the title. Up sorts A-Z and down sorts Z-A. Titles beginning with numbers or punctuation appear under `#`; letters from non-English scripts, including Hebrew, have their own groups.
- **Author** groups books by author. Up sorts A-Z and down sorts Z-A.

`My Clippings.txt` and `crash_report.txt` at the root of the SD card are not listed in the Library. They remain available in the file browser.

On a button-only device:

- Use **Up/Down** or **Left/Right** to move one row at a time. Hold a direction to move a page at a time.
- Press **Confirm** to open the selected book.
- Press **Back** from the book list to focus the tabs. While the tabs are focused, press **Confirm** to switch to the next tab, hold **Confirm** to reverse the sort direction, press **Up** to open Search, or press **Down** to return to the list.
- In the Recent view, hold **Confirm** on a book to open its options: **Open**, **Remove from Recents** (opened books only), **Delete**, **Refresh Library**, and **Shelves** (favorite and read status).
- In the Title or Author views, hold **Confirm** on a book to collapse the list to its letter or author groups. The matching group remains selected. Press **Confirm** to enter a group, or **Back** to restore the exact book and position you came from.
- While a search is active in the Title or Author views, hold **Confirm** on a book to delete it. Press **Back** to clear the search.

On a touch device, tap tabs, books, and the Search icon directly. Tap the active tab again to reverse its sort direction. Swipe up or down to scroll. Long-press a book in the Recent view to open its options. Long-press a book in a Title or Author view to collapse to the group list, then tap a group to expand it. Swipe a row sideways to reveal a delete button. Tap the refresh icon in the header to rebuild the index.

The index is created automatically the first time the Library is opened, and it is rebuilt after books are added through file transfer. To pick up other file changes or updated metadata, choose **Refresh Library** from a Recent book's options, or tap the refresh icon on a touch device. **Settings → Library → Refresh Library** does the same from any device, including when the Library shows no books. The **Use Book Metadata** setting controls whether the index reads titles and authors stored inside books.

A bar above the buttons shows how full the SD card is, for example "14% full" and "2.1 GB / 14.5 GB"; the text turns bold from 90%. Measuring a large card takes several seconds, so the reader measures it on the way into sleep: after books or files were added or deleted, and otherwise about once an hour. The bar appears once the reader has gone to sleep at least once.

#### 3.4.1 Shelves and Read Status

Each book can be a **Favorite**, and it can have one read status: **Want to Read**, **Reading** or **Finished**. To change them, open the book's **Shelves** menu:

- In the Library, hold **Confirm** (or long-press on a touch device) on a book in the Recent view or on a shelf, then choose **Shelves**.
- While reading, open the Reader Menu and choose **Shelves**. On the X4 Pro, tap the middle of the page to open the toolbar, then tap **More**, then **Shelves**.

The menu offers **Add to Favorites** (or **Remove from Favorites**), the three statuses, and **No Status**, which clears the status but keeps the favorite. The current status is selected when the menu opens.

The reader also sets the status for you. When you turn at least one page in a book that has no status or is marked Want to Read, it becomes **Reading**. When you read to the end (99% or more), it becomes **Finished**. A Finished book stays Finished when you read it again; choose a status yourself to change it.

The **Shelves** tab lists five shelves. Select one to see its books:

- **Favorites**, **Want to Read**, **Reading** and **Finished** list their books by title.
- **Series** groups books by the series named inside the EPUB (Calibre series, or an EPUB 3 collection of type series). Books are listed under the series name in series order, with the book's number, for example "#3", next to the author. The first time you open Series, the reader reads every EPUB once, under a progress bar; press any button to stop, and it continues from there next time. After that, only new or changed books are read. The Series shelf lists up to 256 series on the X3 and X4 (1,024 on the X4 Classic and X4 Pro); books of further series are left out.

Search on the Shelves tab searches the whole library, not only the open shelf; press **Back** to clear the search and return to the shelf. Press **Back** to return from a shelf to the list of shelves. Press **Confirm** on a book to open it; hold **Confirm** for its options (**Open**, **Shelves**, **Delete**). A book you take off a shelf disappears from it at once.

Shelves are stored on the SD card in `/.crosspoint/shelves.jsonl`, so they survive a Library refresh and a firmware update. A book keeps its shelves when you rename or move it on the reader or over Wi-Fi. A book replaced at the same place (for example sent again from Calibre) keeps them. A book moved to another folder on a computer keeps them too, as long as its file name and size stay the same; a book renamed on a computer loses them. Deleting a book does not erase its entry, so a copy put back at the same place returns to its shelves. Series details are kept in `/.crosspoint/series.bin`, which can be deleted at any time; it is rebuilt the next time you open Series.

### 3.5 Send Files over Wi-Fi Screen

The Send Files over Wi-Fi screen allows you to upload and manage files on the device. When you enter the screen, choose **Join a Network**, **Calibre Wireless**, or **Create Hotspot**. The reader then starts the web server for the selected mode. The screen also lists **Get Books**, which opens your OPDS catalogs; with no server configured it opens the server list so you can add one (see [OPDS Servers](#365-opds-servers-multiple-libraries)). When a server is configured, Get Books is at the top of the Home screen menu instead.

See the [web server docs](./docs/webserver.md) for more information on how to connect to the web server and upload files.

The web interface also supports **WebDAV**, allowing you to mount the device as a network drive and manage files directly from your computer's file manager.

Download links for files already on the device are available in the web interface, so you can retrieve books or screenshots over Wi-Fi without connecting a cable.

A **Wi-Fi signal strength indicator** (dBm) is displayed on-screen during joined-network web server sessions.

> [!TIP]
> Advanced users can also manage files programmatically or via the command line using `curl`. See the [web server docs](./docs/webserver.md) for details.
> [!TIP]
> If your EPUBs have compatibility issues, you can run the built-in **EPUB Optimizer** directly from the device to clean up and reprocess books for better rendering.

### 3.6 Settings

Settings are grouped into **System**, **Display**, **Reader**, **Controls**, **Library**, and **Connectivity**. System contains language, keyboard layouts, hidden-file visibility, file-extension visibility, Passcode Lock, Clock (where available), firmware updates, and About. Library contains Use Book Metadata, Hide New Files in Recent, Clear Read Books from Recent List, Move Finished Books to Read Folder, and Refresh Library. Time to Auto-Sleep is under Display; Clear Reading Cache is under Reader. Connectivity contains Wi-Fi, Bluetooth Page Turner, CrossPoint Sync, OPDS, and the Plugins toggle. The options below describe these settings.

#### 3.6.1 Display

- **Sleep Screen**: Which sleep screen to display when the device sleeps:
  
  - "NovelKite" (default) - The sleeping NovelKite kite, in its nightcap, with "Powered by NovelKite" and, below it, "even when it's sleeping"
  - "Dark" - The same, on a black background
  - "Light" - The same, on a white background
  - "Reading Stats" - Your reading today, streak, last 7 days and words per minute, with a bar for each of the last 7 days and the last book's progress; see [Reading Stats](#311-reading-stats)
  - "Highlight" - One of your saved clippings, with its book's title and author; see [Highlight](#highlight) below
  - "Custom" - Custom images from the SD card; see [Sleep Screen](#37-sleep-screen) below for more information
  - "Cover" - The book cover image
  - "None" - A blank screen
  - "Cover + Custom" - The book cover image while actively reading, falls back to "Custom" behavior otherwise
  - "Quick resume" - The text of the last page read will be displayed on the sleep screen and a moon icon is shown on the edge of the screen. Waking up the device will return to the same page of the opened book. This is useful for quickly resuming reading without waiting for the device to fully wake up and load the book.
  - "Transparent" - A transparent overlay image drawn over the current screen; see [Sleep Screen](#37-sleep-screen) below for more information
  - "Cover + Transparent" - The transparent overlay image drawn over the cover of the last opened book, falls back to "Transparent" behavior if there is no book cover
- **Start-up Animation** (on by default): When the reader starts or wakes from sleep, the NovelKite kite bobs briefly before it rests, which adds about two seconds. With it off, starting shows the still logo and waking goes straight back to where you were. A Quick Resume wake (see above) and a wake in Night Mode skip it.
- **Sleep Screen Cover Mode**: How to display the book cover or custom sleep image:
  
  - "Fit" (default) - Scale the image to fit centered on the screen, padding with white borders as necessary
  - "Crop" - Scale the image and crop as necessary to try to fill the screen

- **Sleep Screen Cover Filter**: What filter will be applied to the book cover when "Cover" sleep screen is selected:
  
  - "None" (default) - The cover image will be converted to a grayscale image and displayed as it is
  - "Contrast" - The image will be displayed as a black & white image without grayscale conversion
  - "Inverted" - The image will be inverted as in white & black and will be displayed without grayscale conversion

- **Sleep Screen Highlight** (on the reader, shown only when **Sleep Screen** is "Highlight"; the web settings page always shows it): Which clipping the sleep screen shows:

  - "Random" (default) - A different clipping from any book each time
  - "Latest" - The most recent clipping

- **Show Highlight Now** (on the reader only, shown when **Sleep Screen** is "Highlight"): Shows the sleep screen as it will look. If you have no clippings yet, it says so instead. Press **Back** or **Confirm**, or tap, to return.

- **Quick Resume on Auto-Sleep**: Whether to enable the "Quick Resume" sleep screen when the device goes to sleep due to inactivity (Display > Time to Auto-Sleep). This is useful for quickly resuming reading without waiting for the device to fully wake up and load the book. This overwrites the Sleep Screen Cover Mode when enabled.

- **Status Bar**: Configure the status bar displayed while reading:
  
  - "None" - No status bar
  - "No Progress" - Show status bar without reading progress
  - "Full w/ Percentage" - Show status bar with book progress (as percentage)
  - "Full w/ Book Bar" - Show status bar with book progress (as bar)
  - "Book Bar Only" - Show book progress (as bar)
  - "Full w/ Chapter Bar" - Show status bar with chapter progress (as bar)

- **Hide Battery %**: Configure where to suppress the battery percentage display in the status bar; the battery icon will still be shown:
  
  - "Never" (default) - Always show battery percentage
  - "In Reader" - Show battery percentage everywhere except in reading mode
  - "Always" - Always hide battery percentage

- **Refresh Frequency**: Choose a full refresh every 1, 5, 10, 15, or 30 pages to reduce ghosting. Select **Never** to turn off periodic full refreshes.

- **UI Theme**: Set which UI theme to use:
  
  - "NovelKite Tiles" - The standard look: the **[Home Screen](#31-home-screen)** menu is a grid of tiles with large icons and short names under the book. **Left** and **Right** move through the tiles; on a touch screen, tap a tile to open it
  - "NovelKite Classic" - Rounded elements and a list menu with icons
  - "Classic" - The original CrossPoint Reader look
  - "Lyra Extended" - NovelKite Classic, but displays 3 books instead of 1 on the **[Home Screen](#31-home-screen)**
  - "RoundedRaff" - A rounded theme with additional visual styling
  - "Cover Grid" - Home shows your books as a grid of covers (readers with extra memory, like the X4 Pro)

- **UI Font**: Choose the font used for menus, library titles, and other interface text. See [Menu Fonts](docs/sd-card-fonts.md#menu-fonts) for supported files and sizes.

- **Sunlight Fading Fix**: Configure whether to enable a software-fix for the issue where white X4 models may fade when used in direct sunlight:
  
  - "OFF" (default) - Disable the fix
  - "ON" - Enable the fix

- **Night Mode**: Show white text on a black background everywhere except the sleep screen. Pictures keep their normal look: book covers, photos in the photo viewer, and pictures inside books are not turned into negatives. On devices that cannot show gray in Night Mode, pictures are shown in black and white dots instead. You can also switch it from the Control Center (touch devices), the reader menu, or the slide switch (if it is set to Night Mode).

- **Night Shift**: Turn Night Mode on and off at set times each day. It appears only on devices with a clock, and not while the slide switch is set to Night Mode; set your time zone under System > Clock first.
  
  - **Starts at** (default 9:00 PM / 21:00) - When Night Mode turns on
  - **Ends at** (default 7:00 AM / 07:00) - When Night Mode turns off
  
  The times are shown in your clock format and can be set in half-hour steps. On the device, they appear only while Night Shift is on. If you switch Night Mode yourself, your choice stays until the next start or end time, even if the device was asleep when it passed. The change can take up to a minute to appear, and it is applied when the device wakes up. Night Shift does nothing until the clock knows the time.

#### 3.6.2 Reader

- **Reader Font Family**: Choose the font used for reading:
  
  - "Noto Sans" (default) - Google's sans-serif font
  - Installed SD card families

- **Reader Font Size**: Choose a point size. The built-in font offers 12, 14, 16, and 18 pt. Direct TTF/OTF/TTC fonts offer every whole point size from 8 pt up to a device-dependent maximum. A `.cpfont` family offers the sizes installed for that family.

- **Reader Line Spacing**: Space added between lines, as a percentage of font size: 0%, +10%, +20% (default), +30%, +45%, +60%, or +75%.

- **Reader Screen Margin**: Controls the screen margins in Reading Mode between 5 and 40 pixels in 5-pixel increments.

- **Reader Paragraph Alignment**: Set the alignment of paragraphs; options are "Justified" (default), "Left", "Center", or "Right".

- **Embedded Style**: Whether to use the EPUB file's embedded HTML and CSS stylisation and formatting; options are "ON" or "OFF".

- **Publisher Fonts**: On devices with external RAM, open **Text Settings → Style** to choose how fonts embedded in an EPUB are used. **Embedded Style** must be on, and the book must contain supported font files.
  - **Off**: Use your selected reading font instead of the book's embedded fonts.
  - **Ignore Body Font** (default): Use your selected reading font instead of the publisher's main body font. Allow other embedded fonts from the book. Text using the same font family as the book's body also uses your selected reading font.
  - **All Text**: Use the book's embedded fonts wherever they are specified and supported, with your reading font as the fallback.

- **Hyphenation**: Whether to hyphenate text in Reading Mode; options are "ON" or "OFF". Korean text wraps only at spaces when "OFF"; when "ON", a Korean word may also wrap at the end of a line between syllables or where it meets digits, Latin letters, or brackets (no hyphen is drawn).
  The book's language (from the book itself) selects the hyphenation rules. Built in: English, French, German, Spanish, Italian, Portuguese, Polish, Russian, Ukrainian, Swedish, Finnish, Danish, Catalan (and Valencian), Croatian (and Bosnian), Slovenian, Lithuanian, Turkish, Bulgarian and Belarusian. Dutch, Czech and Slovak, and on the X4 Pro and X4 Classic also Norwegian and Hungarian, use a file in the `hyphenation` folder on the SD card. A reader with your NovelKite account downloads these files by itself on the way into sleep. To add one by hand, copy the language's file from [typst/hypher](https://github.com/typst/hypher/tree/main/tries) (for example `nl.bin`) to `/hyphenation/` (the license notices are in `/hyphenation/LICENSE.txt` when the reader downloads the files). A book you opened before its language's file arrived keeps its unhyphenated pages: delete the book's cache to lay it out again. On the X3 and X4 a file must be 128 KB or smaller; when a language is used, the reader copies its file into internal flash, where it stays until the space is needed for something else.

- **Reading Orientation**: Set the screen orientation for reading EPUB files:
  
  - "Portrait" (default) - Standard portrait orientation
  - "Landscape CW" - Landscape, rotated clockwise
  - "Portrait 180°" - Portrait, upside down
  - "Landscape CCW" - Landscape, rotated counter-clockwise

- **Auto Flip** (X3 only): Rotate the screen to match how you hold the reader, in EPUB books:
  
  - "Off" (default) - Reading Orientation changes only when you change it
  - "Upside down only" - Rotate the screen when you turn the reader upside down
  - "All directions" - Also rotate the screen when you hold the reader sideways

  The screen rotates after you hold the reader the new way for about a second, not while it lies flat or while a menu is open. If you choose a Reading Orientation yourself, it stays until you turn the reader to another side, even if you close the book or the reader sleeps.

- **Extra Paragraph Spacing**: Add vertical space between paragraphs in Reading Mode when "ON".

- **Paragraph Indentation**: Set first-line paragraph indentation in **Text Settings → Layout** or the web settings page:
  - "Book's Style" - Follow the EPUB's CSS `text-indent` when **Embedded Style** is on, or use no indent when it is off.
  - "0"–"5" - Override non-negative first-line indentation with a fixed width in spaces ("0" keeps the first line flush). Negative hanging indents from the book's CSS are preserved when **Embedded Style** is on.

- **Dictionary**: Select the StarDict dictionary used for word lookups while reading, or "None" to disable lookups. A dictionary chosen on your NovelKite account page appears here by itself once downloaded (see [Dictionary Lookup](#dictionary-lookup)). *(Only shown when at least one dictionary folder exists under `/dictionaries/` on the SD card — see [docs/dictionary.md](docs/dictionary.md) for setup and usage.)*

- **Text Anti-Aliasing**: Whether to show smooth grey edges (anti-aliasing) on text in reading mode. Note this slows down page turns slightly.

- **Images**: How embedded images (JPG/PNG/GIF) in EPUB files are shown. GIFs render only the first frame; interlaced GIFs are not supported. Pictures are shown at twice their pixel size (or their CSS px size), up to the text width and the page height; small symbols inside text keep their size.
  - **Display** (default): images in gray levels. Pages with images take an extra grayscale refresh.
  - **Placeholder**: the image's alt text in place of the image.
  - **Suppress**: images are left out.
  - **Black & White**: images drawn as a black-and-white dot pattern. Pages with images turn like text pages, without the extra refresh.

- **Focus Reading**: Bolds the first part of each word to create visual fixation points, similar to Bionic Reading. This can help improve reading speed and focus; options are "ON" or "OFF" (default).

- **Reading Guidelines**: Draws a thin horizontal line under each line of body text in EPUB, TXT and Markdown books. Headings and blank lines get no line. With a line spacing of 0%, the line can touch tall letters below it. In Japanese books, it can also touch the small reading marks (ruby) of the next line at +10% and +20% spacing. Options are "ON" or "OFF" (default).

#### 3.6.3 Controls

Controls are grouped into Home button gestures, Power button, Front buttons,
Side buttons, and Taps and gestures where supported by the device. See the
[Controls guide](docs/controls.md) for the menu hierarchy and X4 Pro double-click actions.

- **Remap Front Buttons**: A menu for customising the function of each bottom edge button.

- **Layout (reader only)**: Swap the order of the up and down side buttons from "Prev/Next" (default) to "Next/Prev". You can also disable them entirely. This change is only in effect when reading.

- **Orient Front Buttons**: Make front-button directions follow the reading orientation. Available on devices without touch.
- **Orient Side Buttons**: Available on all supported devices with side page buttons, including touch and button-only devices. Reverse the reader's selected **Layout (reader only)** in both landscape modes when enabled. Normal portrait always keeps the selected layout, and upside-down portrait always reverses it, whether this option is on or off. Layouts that give both buttons the same action, or disable them, are unchanged. This option is off by default, including when upgrading from a version without it. Existing saved choices are preserved.

- **Page turn long press**: Set the action for a long press of a page-turn button.
  Open **Settings → Controls → Front buttons** or **Settings → Controls → Side buttons** on supported devices.
  Both entries change the same setting:

  - "Off" (default) - No special long-press action.
  - "Chapter Skip" - In EPUBs, hold Next to open the next chapter or Previous to return to the chapter start. At the chapter start, hold Previous to open the previous chapter.
  - "Orientation Change" - Hold a page-turn button to rotate the reading orientation.

- **Menu long press**: Selects the function bound to holding the menu button (Confirm) while reading an EPUB. **Cycles through the available functions** each time the setting is selected — additional functions may be added in future releases, so this is not a binary on/off toggle. A short press of Confirm always opens the reader menu as normal:
  - "Bookmark" (default) - Hold Confirm (~0.4 second) to drop a bookmark at the current page.
  - "CrossPoint Sync" - Hold Confirm (~1 second) to launch KOReader sync directly.
  - "Dictionary" - Hold Confirm (~0.4 second) to start dictionary word selection on the current page (see [docs/dictionary.md](docs/dictionary.md)).
  - "Create Clipping" - Hold Confirm (~0.4 second) to start clipping selection on the current page.
  - "Disabled" - Long-press is ignored; only short-press opens the reader menu.

- **Short click**: Controls the effect of a short click of the power button:
  
  - "Ignore" (default) - Require a long press to turn off the device
  - "Sleep" - A short press puts the device into sleep mode
  - "Page Turn" - A short press in reading mode turns to the next page; a long press turns the device off
  - "Links and Footnotes" - A short press in reading mode opens link selection. If the page has only one link, it opens directly. After following a link, a short press returns to the previous location.
  - "Refresh" - A short press triggers a manual full-screen refresh, useful for clearing ghosting

**Tap Zones** (Settings → Controls → Taps and gestures, X4 Pro only)

A 3×3 grid sits over the reading page, and each cell can do something different when tapped. Tap a cell, then choose an action: None, Previous Page, Next Page, Reader Menu, Text Settings, Toggle Bookmark, Bookmarks, Refresh Screen, or Exit (leaves the book). Text Settings, Toggle Bookmark, and Bookmarks only work in EPUBs. At least one cell must open the Reader Menu, so you can't lock yourself out.

By default only the center cell is set, to Reader Menu. Set the other cells to Previous Page or Next Page to turn pages by tapping. The reset button brings back the default layout.

**Taps and gestures** also holds the swipe options, which are separate from the grid:

- **Swipe for Next Page** and **Swipe for Previous Page** (both on by default): Swipe left or right to turn the page.
- **Swipe Up for Reader Menu** (X4 Pro only, off by default): Swipe up from the bottom edge to open the reader menu.

Right-to-left books (Hebrew, Arabic, Persian) mirror the grid and the page-turn swipes. A layout with Previous Page on the left therefore has it on the right in those books.

Older settings carry over when you update: your old tap page-turn choices become grid cells, and swipe choices become the swipe options. Swipe Up for the reader menu carries over too. The old "Menu: Off" choice is dropped, so the center cell opens the reader menu. Set that cell to None and another cell to Reader Menu to move it.

#### 3.6.4 System

**About** shows your reader model and its NovelKite version.

- **Time to Auto-Sleep** (**Settings → Display**): Set the duration of inactivity before the device automatically goes to sleep; options are 1, 3, 5, 10 (default), 15 or 30 minutes.

- **Wi-Fi Networks**: Connect to Wi-Fi networks for file transfers and firmware updates.

- **Bluetooth Page Turner** (**Settings → Connectivity**): Enable Bluetooth, then open **Scan for Remotes** to connect a page turner. **Paired Remotes** lists saved remotes; selecting a row marked **Forget** removes it. Once connected, open **Map Buttons**, choose a page, chapter, Confirm, Back, reader menu, or clipping action, and press the remote button within 15 seconds. Release the button within 15 seconds: a hold of at least 0.7 seconds is mapped separately from its tap. If the remote never reports a release, learning waits 15 seconds and saves the press as a tap. Hold Confirm on an action, or long-press its row, to clear it. Back cancels learning or returns to the Bluetooth menu. Mapping is optional: without custom mappings, the default remote controls remain available. Each button gesture maps to one action; assigning it again replaces its previous action. Confirm and Back act like the device buttons while reading and in the reader list menu. Next/Previous Page navigate items while a reader menu is open and turn pages when it is closed. Bluetooth can also be toggled from the reader list menu or the toolbar’s **More** menu.

- **CrossPoint Sync**: Settings for syncing book progress with CrossPoint Sync or a compatible KOSync server. **Smart sync** is the default for new configurations and auto-resolves simple push/pull decisions. Existing credential files retain **Ask every time** when migrated; you can switch Sync Behavior at any time if you prefer manual confirmation.

- **OPDS Servers**: Manage one or more OPDS [(Open Publication Distribution System)](https://en.wikipedia.org/wiki/Open_Publication_Distribution_System) libraries for browsing and downloading books. See [OPDS Servers (Multiple Libraries)](#365-opds-servers-multiple-libraries) below.

- **Clear Reading Cache** (**Settings → Reader**): Clear the internal SD card cache.

- **Use book metadata**: Read the title and author stored inside each book when the Library index is rebuilt. When disabled or unavailable, the Library uses the filename.

- **Refresh Library** (**Settings → Library**): Rescan the SD card for books while preserving the arrival history of books already in the index.

- **Passcode Lock** (off by default): Ask for a 4-digit passcode every time the reader starts or wakes from sleep, before Home or your book appears. The sleep screen itself does not change, so a Cover or Quick Resume sleep screen still shows the cover or page. Choose **Passcode Lock** to turn it on: pick four digits, then enter them again to confirm. Turning it off, and **Change Passcode** (shown while the lock is on), ask for the current passcode first. When you have already unlocked the reader and it restarts by itself, for example to install an update you chose, it does not ask again. If the reader ever cannot read its saved passcode, the screen shows "Forgot it?" instead of "Wrong passcode": use the reset file described under [Forgotten passcode](#forgotten-passcode).

  To enter the passcode with buttons, use Left and Right (or the side buttons) to change the digit in the highlighted box, press Confirm to move to the next box, and press Back to delete the last digit. In Settings, pressing Back with nothing typed cancels. On the X4 Pro, tap the digits on the number pad; ⌫ deletes the last digit; tap Cancel to leave (when turning on/off or changing).

  After five wrong passcodes the reader makes you wait 30 seconds before the next try, and each further wrong try doubles the wait, up to 5 minutes. The screen shows the time left in whole minutes, rounded up; in the last 50 seconds it counts down in steps of 10 seconds ("Try again in 50 s", "40 s" and so on). The wait counts down only while the reader is on: if it goes to sleep or is turned off, the wait pauses and continues from where it stopped at the next start, so turning the reader off and on does not skip it. A Bluetooth page turner can't unlock the reader.

  The passcode is a privacy lock against casual eyes, not encryption: your books and files on the SD card are not encrypted, and anyone who takes the card out can read it on a computer. The reader keeps only a scrambled (hashed) form of the passcode, never the digits. If you forget it, see [Forgotten passcode](#forgotten-passcode).

- **Check for updates**: Check for NovelKite updates over Wi-Fi. NovelKite also checks by itself about once a day when you put the reader to sleep, if a saved Wi-Fi network is in range and the battery is at least 20%. When an update is found, the Home screen shows **NovelKite update ready** the next time you wake the reader. Choose **Install now** to install it; the reader restarts when done. Choose **Later** to skip it for now; you will be asked again after a later daily check. Firmware can also be updated without a USB connection by placing a `firmware.bin` file on the SD card. None of these options, including the daily check, is available on the BOOX Picco, which is updated over USB. The screen may flash once when the result appears.

- **Plugins** (**Settings → Connectivity**): Enable or disable SD-card plugins. Clean installs start disabled; upgrades with existing plugins are kept enabled automatically. Disabling plugins leaves all plugin files on the SD card but stops plugin discovery and execution until they are enabled again.
  - Enabling plugins adds **Open Plugins** right below this setting, even when no plugins are installed yet; the Home screen keeps Get Books by NovelKite. Sideloaded SD-card plugins work without Plugin Hub.
  - Open **Settings → Connectivity → Open Plugins** to view installed plugins. Hold **Confirm** on a selected installed plugin for one second (or long-press its row on a touch device) to open an uninstall confirmation. Confirming deletes that plugin's installed folder and files; cancelling leaves it installed. If no usable on-device Plugin Hub is available and its installer has not been hidden, a **Plugin Hub — Download, discover, and update plugins** entry is also shown. A manually sideloaded Hub with a valid `device.json` is recognized without requiring the optional README or browser files.
  - Selecting that Plugin Hub entry offers **Install**, **Hide**, or **Cancel**. **Install** downloads Plugin Hub over Wi-Fi. If you back out of Wi-Fi selection, installation is cancelled, Wi-Fi is turned back off, and you return to Plugins with the installer still available. **Hide** removes only the Plugin Hub install entry; it does not disable plugins or affect sideloaded plugins. **Cancel** leaves the entry unchanged.
  - **Hide** persists across reboots. Setting **Settings → Connectivity → Plugins** to **Enabled** again brings the installer back.
  - Plugins with web settings appear on the **Plugins** page of the web UI while **Send Files over Wi-Fi** is running. Its link is hidden while plugins are disabled.
  - Plugin Hub is optional. Users who prefer manual installation can download it directly from [crosspoint-plugin-hub releases](https://github.com/crosspoint-reader/crosspoint-plugin-hub/releases) and copy/extract the `pluginhub` folder so it ends up at `/.crosspoint/plugins/pluginhub/`, `/plugins/pluginhub/`, or `/.plugins/pluginhub/`. Once installed, Plugin Hub appears as a normal entry under **Settings → Connectivity → Open Plugins**.

- **Language**: Set the UI language. NovelKite's menus come in 37 languages: English, Arabic, Azerbaijani, Belarusian, Bosnian, Brazilian Portuguese, Bulgarian, Catalan, Chinese (Simplified), Czech, Danish, Dutch, European Portuguese, Finnish, French, German, Hebrew, Hungarian, Indonesian, Italian, Japanese, Kazakh, Lithuanian, Malay, Norwegian Bokmål, Persian, Polish, Romanian, Russian, Slovak, Slovenian, Spanish, Swedish, Turkish, Ukrainian, Valencian and Vietnamese (plus CrossPoint's playful Orangutan). The Chinese and Japanese menus are built in and need no font on the card; book titles and book text in those scripts still need an SD card font (see [Custom Fonts](#38-custom-fonts-sd-card)).

- **Manage Fonts**: Browse, download, and manage custom font families installed from the SD card. See [Custom Fonts (SD Card)](#38-custom-fonts-sd-card) for more information.

#### 3.6.5 OPDS Servers (Multiple Libraries)

NovelKite supports saving multiple OPDS servers and switching between them when browsing catalogs. Browse them from **Get Books** on the Home screen (when a server is saved), otherwise from **Send Files over Wi-Fi -> Get Books**. With one server saved, Get Books opens its catalog directly; otherwise it shows a **Where to get books** list of your saved servers by name (server addresses appear only under Settings).

1. Open **Settings -> Connectivity -> OPDS Servers**.

2. Select **Add Server** to create a new entry, or select an existing server to edit it.

3. Configure these fields:
   
   - **Server Name**: Optional display name (for example, "Home Calibre" or "Public Catalog").
   
   - **OPDS Server URL**: Full catalog root URL (for Calibre Content Server, usually ends with `/opds`).
   
   - **Username / Password**: Optional credentials for authenticated servers.

4. Use **Delete Server** inside a server entry to remove it.

Behavior notes:

- You can store up to 8 OPDS servers.
- After a book finishes downloading, a **Download complete** prompt offers **Read now** (opens the book), **Get more books** (stays in the catalog; Back does the same), or **Go to Library**. Opening the book or the Library briefly restarts the reader to turn Wi-Fi off; this is expected.
- OPDS authentication supports HTTP Basic auth. If you use Calibre Content Server with authentication enabled, set it to Basic (not Digest).

You can also manage OPDS servers from the web interface while **Send Files over Wi-Fi** is running:

1. Connect to the device web UI.
2. Open `http://<device-ip>/settings`.
3. Use the **OPDS Servers** card to add, edit, or delete entries.

For web-based Wi-Fi network management, see [Web Settings (Wi-Fi + OPDS)](#366-web-settings-wi-fi--opds).

#### 3.6.6 Web Settings (Wi-Fi + OPDS)

While **Send Files over Wi-Fi** is running, the web settings page includes management cards for both **Wi-Fi Networks** and **OPDS Servers**.

1. On device: open **Send Files over Wi-Fi** and connect through **Join a Network** or **Create Hotspot**.
2. In a browser, open `http://<device-ip>/settings` or `http://novelkite.local`.
3. In **Wi-Fi Networks**, add, edit, or delete saved network entries (SSID + optional password).
4. In **OPDS Servers**, add, edit, or delete OPDS catalogs.

Behavior notes:

- Passwords are never shown back in the web UI after saving.
- Leaving Password blank while editing keeps the existing saved password unchanged.
- The web UI can save hidden-network SSIDs, but connecting to hidden networks still depends on the device-side Wi-Fi connection flow.

### 3.7 Sleep Screen

The **Sleep Screen** setting controls what is displayed when the device goes to sleep:

| Mode               | Behavior                                                                                                                     |
| ------------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| **NovelKite** (default) | The sleeping NovelKite kite, in its nightcap, with "Powered by NovelKite" and, below it, "even when it's sleeping". |
| **Dark**           | The same, on a dark background.                                                                                              |
| **Light**          | The same, on a white background.                                                                                             |
| **Reading Stats**  | Today's reading, your streak, the last 7 days and words per minute, a bar for each of the last 7 days, and the last book's progress and time left (see [Reading Stats](#311-reading-stats)). |
| **Highlight**      | One of your saved clippings, with its book's title and author (see [Highlight](#highlight) below). Falls back to the cover of the open book, or to **NovelKite**, until you save a clipping. |
| **Custom**         | A custom image from the SD card (see below). Falls back to **Dark** if no custom image is found.                             |
| **Cover**          | The cover of the currently open book. Falls back to **Dark** if no book is open.                                             |
| **Cover + Custom** | The cover of the currently open book, shown only while actively reading. Falls back to **Custom** behavior when not reading. |
| **Transparent**    | A BMP or PNG overlay drawn over the current screen. Supports PNG and 32-bit BGRA alpha transparency, and treats white as transparent in regular BMPs. Falls back to **Dark** if no valid overlay image is found. |
| **Cover + Transparent** | The **Transparent** overlay drawn over the cover of the last opened book, from any screen. Falls back to **Transparent** behavior if there is no book cover, and to the plain cover if no valid overlay image is found. |
| **None**           | A blank screen.                                                                                                              |

#### Cover settings

When using **Custom**, **Cover**, **Cover + Custom** or **Cover + Transparent**, two additional settings apply:

- **Sleep Screen Cover Mode**: **Fit** (scale to fit, white borders) or **Crop** (scale and crop to fill the screen).
- **Sleep Screen Cover Filter**: **None** (grayscale), **Contrast** (black & white), or **Inverted** (inverted black & white).

#### Highlight

The **Highlight** sleep screen shows a passage you saved as a clipping (see [Clippings and Highlights](#53-clippings-and-highlights)), centered, with the book's title and author below it. **Sleep Screen Highlight** chooses a random clipping from all your books each time, or always the most recent one. A long passage is shown in a smaller size, and if it still does not fit, it ends with "…". The passage uses the menu font, so it shows the languages and scripts the menus can show.

Until you save your first clipping, the reader shows the cover of the open book instead, or the **NovelKite** screen if no book is open. To see the screen without going to sleep, choose **Settings → Display → Show Highlight Now**.

#### Custom images

To use custom sleep images, set the sleep screen mode to **Custom** or **Cover + Custom**, then place images on the SD card:

- **Multiple Images (recommended):** Create a `.sleep` directory in the root of the SD card and place any number of `.bmp` images inside. One will be randomly selected each time the device sleeps. Images in a `sleep` directory are picked from too, together with `.sleep`; photos marked **Sleep screen** on your NovelKite account page go there (see [Files & Photos](#33-files--photos-screen)).
- **Single Image:** Place a file named `sleep.bmp` in the root directory. This takes priority over the `.sleep`/`sleep` directories.

Like book covers, custom images are scaled to the screen using **Sleep Screen Cover Mode**. The first sleep with a new image takes longer while it is converted.

#### Transparent overlay images

To use transparent sleep overlays, set the sleep screen mode to **Transparent** or **Cover + Transparent**, then place BMP or PNG files on the SD card:

- **Multiple Images (recommended):** Create a `.sleep-overlay` directory in the root of the SD card and place any number of valid overlay `.bmp` or `.png` images inside. One will be randomly selected each time the device sleeps. A directory named `sleep-overlay` is also accepted as a fallback.
- **Single Image:** Place `sleep-overlay.bmp` or `sleep-overlay.png` in the root directory. A root BMP takes priority over a root PNG, and both take priority over the `.sleep-overlay`/`sleep-overlay` directories.

Transparent overlay files are intentionally separate from normal sleep images. Regular BMP formats supported by NovelKite are accepted; white pixels leave the existing screen unchanged. For per-pixel alpha transparency, use a PNG with an alpha channel or a 32-bit BGRA BMP with both visible and non-opaque pixels. Opaque white pixels in alpha images erase the content behind them.

> [!TIP]
> For best results:
> - For non-transparent **Custom** mode, use uncompressed BMP files with 24-bit color depth.
> - For **Transparent** mode, use a PNG or uncompressed 32-bit BGRA BMP for per-pixel alpha, or a regular BMP for white-as-transparent artwork.
> - X4, X4 Classic and X4 Pro: use a resolution of 480x800 pixels to match the screen.
> - X3: use a resolution of 528x792 pixels to match the screen.

> [!TIP]
> In the photo viewer in the **[Files & Photos](#33-files--photos-screen)** screen, press **Confirm** (on touch devices, long-press the image) to set a BMP or JPG picture as the sleep screen cover. PNG pictures can be set only as a **Transparent** overlay. Phone photos are turned the right way up.

---

### 3.8 Custom Fonts (SD Card)

Noto Serif and OpenDyslexic are optional SD card fonts. Install `NotoSerif` to use
the former built-in serif family. On upgrade, an existing Noto Serif selection
uses `NotoSerif` if installed; otherwise, the reader switches to Noto Sans. After
installing the family later, select it in **Settings → Reader → Font Family**.

NovelKite loads additional fonts from the SD card. Custom fonts can add Chinese, Japanese, Korean, and other scripts that the built-in reader fonts lack. If your reader has external RAM (the X4 Pro and X4 Classic), you can copy `.ttf`, `.otf`, and `.ttc` files directly. Otherwise, use `.cpfont` files made from those fonts. 

There are three ways to install fonts:

1. **Download from device (recommended):** Go to **Settings -> Reader -> Manage Fonts**, browse the available font families, and select one to download over Wi-Fi.
2. **Upload via web interface:** While **Send Files over Wi-Fi** is running, open the web UI and use the **Fonts** tab to upload `.cpfont` files. If your device has external RAM, the Fonts tab also accepts `.ttf` and `.otf` files. Choose the folder that contains the font family's files; the picker selects folders, not single files. The Fonts tab does not accept `.ttc` files; on devices with external RAM, copy those to the SD card instead (see item 3).
3. **Manual SD card copy:** Copy `.cpfont` families from the [crosspoint-fonts repository](https://github.com/crosspoint-reader/crosspoint-fonts) to `/.fonts/` or `/fonts/`. If your reader has external RAM, you can also copy TTF/OTF/TTC files there without conversion.
4. **From your NovelKite account:** On your account page at app.novelkite.com, open **Fonts** and tick up to 6 fonts from Google Fonts (see [Fonts from your account](#fonts-from-your-account)).

Once installed, custom fonts appear in **Settings → Reader → Font Family** alongside the built-in fonts.

If the reader shows **Damaged font file**, a `.cpfont` file on the SD card is broken (for example, from an interrupted copy). The affected characters are drawn blank. Delete the font family's folder and install it again.

See [docs/sd-card-fonts.md](./docs/sd-card-fonts.md) for full installation details and SD card folder structure.

#### Fonts from your account

When the card has your NovelKite account (the **Get Books by NovelKite** catalog with its sign-in), the fonts you tick under **Fonts** on your account page at app.novelkite.com come to the reader on the way into sleep over your saved Wi-Fi, about every two hours, when the battery is at 20% or more and the reader's clock is set. The account page offers about 30 popular Google Fonts, already converted for the reader, with a preview of each. A font (about 3-4 MB) usually arrives within a few sleeps; after the next wake it appears in **Settings → Reader → Font Family** and in the reader's text settings under **Font**.

- The reader downloads each font into a hidden folder first and moves it into `/.fonts/` only when every file is complete and checked, so a half-downloaded font never shows in the list.
- When you untick a font, the reader deletes its copy at a later check. A font you are reading with, or using as the UI font, stays until you choose another one.
- The reader only changes font folders it downloaded itself. If a folder with the same name is already on the card (for example, from **Manage Fonts**), the reader leaves it alone and uses it.
- Each font folder holds a `LICENSE.txt` with the font's license (SIL Open Font License or Apache License).

---

## 4. Reading Mode

Once you have opened a book, the button layout changes to facilitate reading.

### Page Turning

| Action            | Buttons                              |
| ----------------- | ------------------------------------ |
| **Previous Page** | Press **Left** _or_ **Side Up** (X4 Pro: the previous-page button, or swipe the page to the right)    |
| **Next Page**     | Press **Right** _or_ **Side Down** (X4 Pro: the next-page button, or swipe the page to the left) |

The role of the side buttons can be swapped in the **[Controls Settings](#363-controls)**.

If the **Short click** setting is set to "Page Turn", you can also turn to the next page by briefly pressing the Power button.

In EPUB books, page-turn presses made while the screen is still refreshing are remembered, up to four in either direction. When the screen is free they are applied together: the reader goes straight to the page you asked for and draws only that one. Four quick presses can therefore show as two screen updates, the first page and then a jump of three.

### Chapter Navigation

To go to another chapter, open the **[Reader Menu](#5-reader-menu)** (press **Confirm**, or tap the middle of the page on the X4 Pro) and choose **Select Chapter**.

To skip chapters with the page buttons instead, set **Page turn long press** to "Chapter Skip" in the **[Controls Settings](#363-controls)** (it is off by default, so a long press can't change chapters by mistake). Then:

* **Next Chapter:** Press and **hold** the next-page button (**Right** or **Side Down**) briefly, then release.
* **Previous Chapter:** Press and **hold** the previous-page button (**Left** or **Side Up**) briefly, then release.

### Auto Page Turn

Auto Page Turn automatically advances pages at a set interval, useful for hands-free reading. This feature can be enabled and configured from the **[Reader Menu](#5-reader-menu)** while reading an EPUB.

### Tilt Page Turn (X3 only)

On the **Xteink X3**, the gyroscope can be used to turn pages by tilting the device. This feature is available in the Controls settings.

To rotate the screen when you turn the reader around, use **Auto Flip** in the **[Reader Settings](#362-reader)**.

### Links and footnotes

Internal EPUB links include chapter links, cross-references, and footnotes. Tap a link on a touchscreen device, or choose "Links and Footnotes" from the Reader Menu to select a link. Press Back to return to the previous location.

If the device sleeps or you close the book after following a link, the book reopens on the page you were viewing. Back still returns you to where you followed the link. The reader keeps the three most recent return positions.

### Dictionary Lookup

Words on the current page can be looked up in a dictionary stored on the SD card.

**Dictionary in one tap (NovelKite):** open your account page at app.novelkite.com, choose **Dictionary**, and pick one for the language you read. You don't need to copy anything. On the way into sleep over your saved Wi-Fi (with at least 20% battery and the reader's clock set), the reader checks your choice at most every two hours, then downloads the dictionary and turns it on in **Settings → Reader → Dictionary**. It downloads for about a minute each time, checking again every 10 minutes while a download is under way, so a big dictionary can take a few sleeps; it picks up where it stopped. It needs room on the SD card for the dictionary. If you start a lookup while it is downloading, the reader says *Dictionary Still Downloading*; before the first download starts it says *No Dictionary Set*. The dictionary goes in its own folder under `/dictionaries/`, with a `LICENSE.txt` that says where it comes from: most are made from Wiktionary (CC BY-SA 4.0), and the FreeDict ones are GPL. If you choose another dictionary, the old one keeps working until the new one is ready, and is then removed; **None** removes it at the next check. The reader never removes a dictionary you copied yourself. If you already use a dictionary of your own, the reader leaves your choice in Settings alone.

**Your own dictionary:** copy a StarDict dictionary to the `/dictionaries/` folder and select it in **Settings → Reader → Dictionary**.

Start a lookup by choosing **Look Up** in the **[Reader Menu](#5-reader-menu)** (or by holding **Confirm**, if the **Menu long press** setting in **[Controls Settings](#363-controls)** is set to "Dictionary"). Use **Left/Right** to highlight a word and press **Confirm**, and the **[Word Panel](#55-word-panel)** shows the start of its definition.

See [docs/dictionary.md](docs/dictionary.md) for supported formats, setup, and where to find dictionaries.

### System Navigation

* **Return to Home:** Press the **Back** button (on the X4 Pro, tap the **Home pad**) to close the book and return to the **[Home](#31-home-screen)** screen.
* **Return to Files & Photos:** Press and hold the **Back** button to close the book and return to the **[Files & Photos](#33-files--photos-screen)** screen.
* **Reader Menu:** Press **Confirm** to open the **[Reader Menu](#5-reader-menu)**, which includes chapter navigation, reading options, and more.
* **Long-press Confirm (configurable):** Holding **Confirm** runs the function chosen by the **Menu long press** setting in **[Controls Settings](#363-controls)** — including bookmarks, KOReader Sync, dictionary lookup, or clipping selection. A short press always opens the Reader Menu.

### Supported Languages

NovelKite renders text using the following Unicode character blocks, enabling support for a wide range of languages:

* **Latin Script (Basic, Supplement, Extended-A/B):** Covers English, German, French, Spanish, Portuguese, Italian, Dutch, Swedish, Norwegian, Danish, Finnish, Polish, Czech, Hungarian, Romanian, Slovak, Slovenian, Turkish, Catalan, and others.
* **Cyrillic Script (Standard and Extended):** Covers Russian, Ukrainian, Belarusian, Bulgarian, Serbian, Macedonian, Kazakh, Kyrgyz, Mongolian, and others.
* **Vietnamese:** Supported via extended Latin glyph coverage in the built-in reader fonts.

The UI includes Arabic and Hebrew (menus use built-in fonts with presentation-form coverage). Built-in **reader** fonts do not cover Chinese, Japanese, Korean, Arabic, Indic scripts (Hindi, Bengali, Tamil, ...), Greek, Hebrew, or Farsi for book text. **CJK, Hebrew, Arabic, Indic, Greek, and other extended scripts can be enabled for reading by installing custom SD card fonts** — see [Custom Fonts (SD Card)](#38-custom-fonts-sd-card). Devanagari, Bengali, Gurmukhi, Gujarati, Odia, Tamil, Telugu, Kannada, Malayalam and Sinhala text is fully shaped (conjuncts, reph and vowel-sign placement) with the matching `NotoSans…` or `NotoSerif…` download fonts; see [docs/sd-card-fonts.md](docs/sd-card-fonts.md#indic-scripts).

---

## 5. Reader Menu

Press **Confirm** while reading to open the Reader Menu. From here you can access reading utilities and navigation options without leaving the book.

The list menu remembers the selected entry while the book stays open. If that entry is no longer available, the cursor returns to the first entry. Closing the book resets the selection.

Available options include:

- **Select Chapter** – Open the table of contents to jump to a specific chapter (see [Chapter Selection](#51-chapter-selection) below).
- **Search in Book** – Find a word or phrase anywhere in the book and jump to it (see [Search in Book](#54-search-in-book) below).
- **Shelves** – Mark the book as a favorite, or set its status to Want to Read, Reading or Finished (see [Shelves and Read Status](#341-shelves-and-read-status)).
- **Links and Footnotes** – Select an internal link on the current page. This option appears when the page contains links.
- **Look Up** – Select a word on the current page, see the start of its definition, then highlight from it, search the book for it or open the full definition (see [Word Panel](#55-word-panel) and [docs/dictionary.md](docs/dictionary.md)). Without a dictionary the entry is called **Select Word**.
- **Bluetooth Page Turner** – Toggle Bluetooth for the saved remote. This entry appears after pairing a remote in **Settings → Connectivity → Bluetooth Page Turner** and disappears if that selected remote is forgotten.
- **Create Clipping** – Select a range of text on the current page and save it as a highlighted clipping.
- **View Clippings** – Open this book's saved clippings *(shown after the first clipping is saved)*.
- **Reading Orientation** – Cycle through screen orientations without leaving the reader.
- **Auto Turn (Pages Per Minute)** – Cycle through automatic page turn speed options for hands-free reading.
- **Go to %** – Jump to a specific position in the book by percentage.
- **Take screenshot** – Save a screenshot of the current page to the `screenshots/` folder.
- **Show page as QR** – Display a QR code encoding the current reading position.
- **Go Home** – Close the book and return to the Home screen.
- **Sync Progress** – Push or pull reading progress with a KOReader sync server (see [Reading Progress Sync](#62-reading-progress-sync-crosspoint-sync)). This entry appears when sync credentials are saved or an enabled plugin subscribes to device events. Without sync credentials, it connects to Wi-Fi to send queued plugin events.
- **Delete Book Cache** – Clear the cached layout data for the current book, forcing a re-index on next open.

Press **Back** at any time to close the menu and return to your current page.

### 5.1 Chapter Selection

Accessible by selecting **Chapters** from the Reader Menu.

1. Use **Left** (or **Side Up**), or **Right** (or **Side Down**) to highlight the desired chapter.
2. Press **Confirm** to jump to that chapter.
3. *Alternatively, press **Back** to cancel and return to your current page.*

---

### 5.2 Bookmarks

Bookmarks can be created to quickly save and restore your place in a book.

To create a bookmark, hold **Confirm** for about half a second while inside a book. A popup will appear letting you know a bookmark was created. The popup message will automatically disappear in a couple of seconds.

To open bookmarks, press **Confirm** while inside a book. Then navigate to the **Bookmarks** menu. Bookmarks can be opened by navigating to them and pressing **Confirm**, which will redirect you to that place in the book. You can delete bookmarks by holding **Confirm** for about 0.7 seconds, and then pressing **Confirm** again to confirm deletion, or **Back** to cancel.

Bookmarks are stored in the `.crosspoint/bookmarks` folder in the JSON format.

### 5.3 Clippings and Highlights

Select **Create Clipping** from the Reader Menu, move to the first word, and press **Confirm**. Move to the last word and press **Confirm** again to save the clipping. On touch devices, press and hold a word in the reader and choose **Highlight from Here** in the **[Word Panel](#55-word-panel)**. Drag either selection handle to adjust the range, then tap **Look Up**, **Clip**, or **Bookmark** above it. Hold the ending handle at the bottom edge or over the final word for one second to extend onto the next preloaded page. Selection covers up to three pages in the same chapter, subject to the 240 selectable-word limit. The toolbar overlays the page without shifting the text. Releasing a handle keeps the selection open; tapping outside the text dismisses it. **Look Up** searches the selected text in your dictionary; **Bookmark** toggles the bookmark on the selection’s final page. Saved ranges with source offsets remain highlighted after changes to font, spacing, orientation, or pagination. Ranges without source offsets can only be highlighted when their saved layout still matches. Press and hold highlighted text to remove that clipping; its deletion is sent on the next manual sync when **Sync Clippings** is enabled.

Select **View Clippings** to browse saved excerpts for the current book. Press **Confirm** to choose **Open** or **Go to Passage**, or hold **Confirm** for about 0.7 seconds to delete it. **Go to Passage** uses the saved text offset and is available for new, source-anchored clippings. Older clippings can still be read or deleted. Touch devices can open a clipping with a tap or delete it with a long press.

Each book can store up to **1,024 clippings on ESP32-S3 devices** or **256 on ESP32-C3 devices**. These limits also apply to clippings downloaded through sync.

The structured clipping store under `.crosspoint/clippings` keeps up to **4 KiB of UTF-8 text per clipping**. Longer selections must be shortened before saving. NovelKite also appends up to **2,000 UTF-8 bytes** of each saved excerpt to `My Clippings.txt` in the root of the SD card, using Kindle-compatible formatting. If that export fails, the clipping remains saved and the message reports the export failure.

Local book and folder moves carry clipping data with them. Deleting a local book removes its local clipping data; it does not delete already synced server copies or historical entries in `My Clippings.txt`. Deleting an individual clipping likewise leaves the text export untouched, but queues its server deletion for the next enabled manual sync. `My Clippings.txt` is an independent append-only export, not the source used to restore or sync highlights.

### 5.4 Search in Book

Select **Search in Book** from the Reader Menu, type a word or phrase, and confirm it on the keyboard. NovelKite looks through the whole book, one chapter at a time. The screen shows which chapter it is on. Press **Back** to stop early; anything found so far stays on the list.

Each result shows the chapter name and the text around the match. Pick one to jump to that page. Press **Back** to leave the list.

- Upper and lower case do not matter, and neither do accents: "eneide" finds "Énéide".
- A phrase can run across lines and paragraphs.
- The list stops at the first **100** results. Search for a longer phrase to narrow it down.
- A big book can take a while, about as long as opening each chapter.
- If the list says **Some chapters skipped**, a chapter could not be read (for example, it is damaged or too large). The other chapters were still searched.
- A search can be about 48 letters long (fewer in alphabets such as Cyrillic, Chinese or Japanese).
- The keyboard remembers your last search while the book stays open.

You can also search for a word on the page without typing it: pick it and choose **Search in Book** in the **[Word Panel](#55-word-panel)**.

### 5.5 Word Panel

Pick a word on the page and a panel opens at the bottom of the screen (at the top when the word is in the lower part, so the word stays visible). It shows:

- the word, and its pronunciation when the dictionary entry has one and the font can draw it;
- the first lines of its definition;
- **Highlight from Here** – start a clipping at this word. Move to the last word and press **Confirm** to save it (see [Clippings and Highlights](#53-clippings-and-highlights));
- **Search in Book** – search the whole book for this word right away, without the keyboard (see [Search in Book](#54-search-in-book)). Edge punctuation such as quotes and commas is left out. **Back** from the results returns to the page;
- **Full Definition** – open the whole entry on its own screen.

If no dictionary has the word, the panel says **Not Found** and still offers the actions (**Full Definition** when a dictionary is selected). If the search takes a moment, the panel shows **Looking Up...** first. Without any dictionary installed it says **No Dictionary Set**.

The dictionary selected in **Settings → Reader → Dictionary** is searched first. If the word is not there, the other installed dictionaries that are already indexed are tried, the ones whose folder name starts with the book's language (for example `en-en`, `English Wiktionary` or `Deutsch`) first. A dictionary that is not selected is never indexed from the panel; select it once to index it. Every dictionary is tried with the word itself before any word form. Word forms are found too: the dictionary's own `.syn` forms first (Wiktionary packages include them), then for English books simple rules such as *running → run*, *children → child*, *wolves → wolf*, *happier → happy*, *went → go*.

**With buttons:** choose **Look Up** in the Reader Menu (it is called **Select Word** when no dictionary is selected), or hold **Confirm** if **Menu long press** is set to "Dictionary". Move to a word with the arrow buttons and press **Confirm**. Use **Left/Right** to choose an action and **Confirm** to run it; **Full Definition** is chosen first when a definition was found. **Back** closes the panel so you can pick another word; press **Back** again to return to the page. After **Highlight from Here**, **Back** clears the clipping start.

**On the X4 Pro:** press and hold a word on the page. When you lift your finger, the panel opens. Tap an action. Tap outside the panel to return to the page. Pressing and holding text that is already highlighted still removes that clipping instead. After choosing **Look Up** (or **Select Word**) in the Reader Menu, tapping a word opens the same panel.

To look up a phrase on the X4 Pro, choose **Create Clipping** in the Reader Menu (or press and hold a word and choose **Highlight from Here**), drag the handles over the words, then tap **Look Up** above them. With buttons, only single words can be looked up.

The first time a dictionary is used, the panel shows **Indexing Dictionary...** while it builds its index.

## 6. Advanced: Calibre and Reading Progress Sync

These features are optional and meant for people who already use Calibre or KOReader. You don't need them to send books to your reader: your [NovelKite inbox](https://app.novelkite.com/) and **Send Files over Wi-Fi** cover that.

### 6.1 Calibre Wireless Transfers

NovelKite can receive books straight from [Calibre](https://calibre-ebook.com/), the free e-book manager for computers. It uses the free **CrossPoint Reader** device plugin for Calibre, which works with NovelKite because NovelKite is based on CrossPoint Reader.

#### Installing the Plugin in Calibre

If you don't already have the plugin installed:

1. Head to https://github.com/crosspoint-reader/calibre-plugins/releases to download the latest version of the crosspoint_reader plugin.
2. Download the zip file.
3. Open Calibre → Preferences → Plugins → Load plugin from file → Select the zip file.
4. Restart Calibre.

#### Configuring the CrossPoint Plugin in Calibre
1. In Calibre select Preferences.
2. In the Preferences dialog select Plugins.
3. In Plugins search for "crosspoint".
4. Click on "Customize plugin".
5. Update the value for "Host" to match the IP for your device.
6. Leave the other settings as they are.
7. [optional] Modify the "Upload path" to point to a subfolder other than the root "/" folder. Enter this as a path relative to the root folder. Example: `/mybooks`
8. Restart Calibre.

<img width="420" height="385" alt="Image" src="https://github.com/user-attachments/assets/01fc7e33-a9a7-48ba-9e26-2e68d1f9daec" />

#### Uploading Books

To upload a book using the CrossPoint plugin in Calibre:

1. On the device: Send Files over Wi-Fi -> Calibre Wireless, then join a network.
2. Select one or more books.
3. Right-click on that selection.
4. Select "Send to Device" > "Send to main memory"

The CrossPoint plugin will connect to your device, create a folder for the book's author in the root folder (or the folder you configured for the plugin), then copy the book into that folder.

<img width="783" height="310" alt="Image" src="https://github.com/user-attachments/assets/741b0909-2e1d-4f16-8af0-2c43fbda5ce6" />

#### Removing a Book

Books cannot be removed from your device through Calibre. Use the web interface instead.

### 6.2 Reading Progress Sync (CrossPoint Sync)

NovelKite can keep your place in a book in step across several readers, and with the KOReader app on phones and computers, through a KOReader-compatible sync server. On the reader this is called **CrossPoint Sync** (**Settings → Connectivity → CrossPoint Sync**). It is optional, and separate from your NovelKite account: the default server is a free service run by the CrossPoint Reader project, not by NovelKite.

**Server Type** controls which progress and metadata format NovelKite sends:

- **CrossPoint** - For the default service or a self-hosted CrossPoint-compatible sync server. Sends standard KOReader progress plus CrossPoint's richer reading position when available.
- **KoSync** - For standard KOReader Sync servers such as `sync.koreader.rocks` or `koreader/kosync`. Uses the strict standard payload without CrossPoint-specific rich position data.
- **Other** - For custom servers that explicitly support CrossPoint's enhanced payload. Rich position is enabled, and when **Send Metadata** is on NovelKite may also send recognized ISBN, ASIN, series name, and series index in addition to title/author metadata.

**Send Metadata** remains the privacy switch for bibliographic data. Turn it off if you want to sync progress without sending title, author, ISBN/ASIN, or series information.

#### With your NovelKite account (set up for you)

When the reader is set up with your NovelKite account (it has the **My NovelKite Inbox** catalog) and CrossPoint Sync has no sign-in and no server of its own yet, the reader sets CrossPoint Sync up for you the next time it starts: the server is `https://app.novelkite.com/sync`, the sign-in is this reader's own NovelKite sign-in, **Server Type** is **CrossPoint**, **Document Matching** is **Binary**, and **Sync Clippings** and **Sync On Sleep** are on. A sign-in and server you entered yourself are never changed. When the setup page gives this reader a new key, the reader takes it on at its next start.

- **What is synced:** your place in each book, bookmarks, clippings (highlights) and reading time. A book is matched by its file, so a book sent from your inbox is the same book on every reader, even if you renamed the file.
- **When:** each time the reader goes to sleep from a book, if a saved Wi-Fi network is in range and the battery is at least 20%. Only the open book is synced. Joining Wi-Fi and syncing together stop after about 20 seconds, although a request already under way on a very slow network can take up to about 15 seconds more. Press **Power** again during the sync to stop it: the reader stops within a moment, skips its other Wi-Fi tasks for that sleep, and sleeps.
- **Never back:** the reader never moves you back on its own. If another reader is further ahead, your place on this reader moves forward the next time you sync (or wake, with **Sync On Wake**).
- **On the web:** the **Reading** section of your account page at [app.novelkite.com](https://app.novelkite.com/) lists your books with how far you are, which reader you last used, your bookmarks count and your clippings.

To stop syncing with your account, turn off **Sync On Sleep** (and **Sync On Wake**, if you turned it on), or enter another server and sign-in in CrossPoint Sync. Clearing only the username is not enough: the reader sets the account up again at its next start.

#### Option A: CrossPoint Sync Server (`sync.crosspointreader.com`, default)

When **Sync Server URL** is left empty, NovelKite uses the free CrossPoint sync server at `https://sync.crosspointreader.com`. It speaks the standard KOReader sync protocol (so KOReader apps can use it too). CrossPoint records page starts as chapter-content offsets and sends the corresponding standard KOReader XPath, so devices with different fonts or layouts can return to the same text.

1. On each reader:

   - Go to **Settings -> Connectivity -> CrossPoint Sync**.

   - Set **Username** and **Password** (enter the plain password; the reader computes MD5 internally, and use the same values on all devices).

   - Leave **Sync Server URL** empty (or set it to `https://sync.crosspointreader.com`).

   - Set **Server Type** to **CrossPoint**.

   - On the first device, run **Sign Up** once to create the account directly from the device. On every other device, just run **Authenticate**.

Accounts are per server. Existing `sync.koreader.rocks` credentials do not exist on the CrossPoint server; either sign up again with the same username/password or use Option B to keep using the legacy server.

#### Option B: Legacy Public KOReader Server (`sync.koreader.rocks`)

Use this if you already sync KOReader devices against the official public server.

1. On each reader:

   - Go to **Settings -> Connectivity -> CrossPoint Sync**.

   - Set **Sync Server URL** to `https://sync.koreader.rocks` (required; an empty URL now points at the CrossPoint server instead).

   - Set **Server Type** to **KoSync**.

   - Set **Username** and **Password** to your existing KOReader Sync credentials.

   - Run **Authenticate**.

2. If you do not have an account yet, run **Sign Up** on the device, or register once with curl:

```bash
USERNAME="user"
PASSWORD="pass"
PASSWORD_MD5="$(printf '%s' "$PASSWORD" | openssl md5 | awk '{print $2}')"

curl -i "https://sync.koreader.rocks/users/create" \
  -H "Accept: application/vnd.koreader.v1+json" \
  -H "Content-Type: application/json" \
  --data "{\"username\":\"$USERNAME\",\"password\":\"$PASSWORD_MD5\"}"
```

When this returns `HTTP 402` with `{"code":2002,"message":"Username is already registered."}`, pick a different username or use that existing account.

#### Option C: Self-Hosted Server (Docker Compose)

1. Start a sync server:

```bash
mkdir -p kosync-quickstart
cd kosync-quickstart

cat > compose.yaml <<'YAML'
services:
  kosync:
    image: koreader/kosync:latest
    ports:
      - "7200:7200"
      - "17200:17200"
    volumes:
      - ./data/redis:/var/lib/redis
    environment:
      - ENABLE_USER_REGISTRATION=true
    restart: unless-stopped
YAML

# Docker
docker compose up -d

# Podman (alternative)
podman compose up -d
```

> [!NOTE]
> `ENABLE_USER_REGISTRATION=true` is convenient for first setup. After creating your users, set it to `false` (or remove it) to avoid unexpected registrations.

2. Verify the server:

```bash
curl -H "Accept: application/vnd.koreader.v1+json" "http://<server-ip>:17200/healthcheck"
# Expected: {"state":"OK"}
```

3. Register a user once.
   NovelKite authenticates against KOReader Sync (`koreader/kosync`) using an MD5 key, so register using the MD5 of your password:

> [!WARNING]
> Sending a reusable MD5-derived password over plain HTTP is insecure.
> Create unique sync-only credentials and do not reuse main account passwords.
> Prefer `https://<server-ip>:7200` whenever traffic leaves a fully trusted LAN or when using untrusted networks.
> Use `curl -k` only for self-signed certificate testing.

```bash
USERNAME="user"
PASSWORD="pass"
PASSWORD_MD5="$(printf '%s' "$PASSWORD" | openssl md5 | awk '{print $2}')"

curl -i "http://<server-ip>:17200/users/create" \
  -H "Accept: application/vnd.koreader.v1+json" \
  -H "Content-Type: application/json" \
  --data "{\"username\":\"$USERNAME\",\"password\":\"$PASSWORD_MD5\"}"
```

If this returns `HTTP 402` with `{"code":2002,"message":"Username is already registered."}`, the account already exists.

4. On each reader:
   
   - Go to **Settings -> Connectivity -> CrossPoint Sync**.
   
   - Set **Username** and **Password** (enter the plain password; the reader computes MD5 internally, and use the same values on all devices).
   
   - Set **Sync Server URL** to `http://<server-ip>:17200`.

   - Set **Server Type** to **KoSync**.
   
   - Run **Authenticate**.

If you use the HTTPS listener, use `https://<server-ip>:7200` (`curl -k` only for self-signed certificate testing).

#### Syncing While Reading

Once any of the options above is set up, press **Confirm** while reading to open the reader menu, then select **Sync Progress**. Alternatively, set **Settings -> Controls -> Front buttons -> Menu long press** to **CrossPoint Sync** and hold Confirm to launch sync directly.

- **Sync Clippings** is off by default. Enable it only for a compatible CrossPoint Sync server; manual **Sync Progress** then uploads and downloads this book’s clippings too. Leave it off for ordinary KOSync servers.
- With the server type set to **CrossPoint** or **Other**, manual **Sync Progress** also syncs this book's bookmarks and uploads your reading sessions, if the server offers these features. If it does not, or this step fails, progress sync still continues.
  - **Bookmarks:** each bookmark's position, text excerpt, and name are uploaded. Bookmarks added, renamed, or deleted on one device appear on your other devices after they sync.
  - **Reading sessions:** NovelKite records each reading session in `/.crosspoint/reading_sessions.jsonl` on the SD card, even before sync is set up, and never trims that file. Each line also stores the book's path and title, which are not uploaded. A sync uploads sessions the server does not have yet, up to 200 per sync, so a long history is uploaded over several syncs. Each session carries the book id, start time, active reading time, time zone offset, and an id that includes this device's hardware address. On readers with a clock chip, start times come from the same clock as the status bar. When the reader's clock is set, each upload also sends its current time, so a compatible server can adjust sessions recorded while that clock was running fast.
- **Sync On Sleep** is off by default (readers set up with a NovelKite account turn it on; see above). When it is on and you put the device to sleep from an EPUB, NovelKite joins a saved Wi-Fi network that is in range, preferring the last one you used (if the battery is at least 20%), and syncs that book after the sleep screen appears: bookmarks, reading sessions, clippings if enabled, and your position. Your position is uploaded only when the server is not further ahead; a further position on the server waits for a manual **Sync Progress**. Going to sleep takes a few seconds longer and uses more battery. If the network is not reachable, the device just sleeps.
- **Sync On Wake** is off by default. When it is on and the reader wakes into an EPUB, it shows your page at once, then joins a saved Wi-Fi network (if the battery is at least 20%) and asks the server for your newest place in that book. Joining Wi-Fi stops after about 8 seconds (up to about 15 with several saved networks); the request itself can take up to about 15 seconds more on a very slow network. If another device is a little further ahead, the reader moves forward to that place. If it is far ahead (5% of the book or more), the reader asks **Continue from N%?**, with the chapter name when there is one: choose **Continue Reading** to go there or **Stay Here** to keep your place. If the server's place is behind yours or the same, nothing changes: the reader never moves you back. Pressing any button while the reader joins Wi-Fi stops the check; once the request has started, buttons work again when it ends. If the reader joined a network, it reloads the page after the check, as after a manual sync. Waking takes a few seconds longer and uses more battery.
- With **Sync Behavior** set to **Ask every time**, choose **Apply Remote** to jump to remote progress or **Upload Local** to push current progress.
- With **Sync Behavior** set to **Smart sync**, NovelKite auto-resolves simple cases: upload when no remote progress exists, confirm and leave both unchanged when local and remote progress are already synchronized, upload when local progress is further ahead, or apply remote when remote progress is further ahead.

---

## 7. Current Limitations & Roadmap

Please note that this firmware is currently in active development. The following features are **not yet supported** but are planned for future updates:

* **Cover Images:** Large cover images embedded into EPUB require several seconds (~10s for ~2000 pixel tall image) to convert for sleep screen and home screen thumbnail. Consider optimizing the EPUB with e.g. https://github.com/bigbag/epub-to-xtc-converter to speed this up.
* **Image Support:** Most JPG, PNG and non-interlaced GIF images in EPUBs render correctly, including book covers. Animated GIFs show only the first frame. Interlaced GIFs are not supported and use an outlined image placeholder.

---

## 8. Troubleshooting and Help

Need help? Email [support@novelkite.com](mailto:support@novelkite.com). Your account, inbox and photos are at [app.novelkite.com](https://app.novelkite.com/).

**Crash reports on SD card:** After a crash, NovelKite saves a crash report, `crash_report.txt`, to the root of the SD card. Please attach it when you email us about a problem.

**If the reader stops responding,** see [Power On / Off](#power-on--off) to restart it.

**If a book makes the reader restart again and again,** NovelKite opens Home instead of that book the next time it starts. On the X3, X4 and X4 Classic you can also hold **Back** while you turn the reader on to start on Home.

If the affected book opens, select Delete Book Cache in the Reader Menu. This clears the cache for that book only and saves your current reading position again. Reopen the book from Home.

If the book does not open or the problem continues, use Settings → Reader → Clear Reading Cache. This clears all saved reading positions, but keeps bookmarks and clippings. It does not reset device configuration or startup state.

If `settings.json` causes the problem, move only `/.crosspoint/settings.json` from the SD card to your computer. This resets device configuration to the defaults. If `state.json` causes the problem, move only `/.crosspoint/state.json` to your computer. This resets startup state, including which book NovelKite opens on startup. Restart the device after you move the affected file.

Do not delete the `.crosspoint` directory. That folder also holds your bookmarks, clippings, shelves and read status, and device settings.

### Forgotten passcode

If you forget your [Passcode Lock](#364-system) passcode, you can turn the lock off from a computer.

- **Add a file to the card (best):** put the card in your computer and create an empty text file named `reset-passcode.txt` at the top level of the card (next to the `Books` folder). Put the card back and turn the reader on. The reader turns the lock off and deletes the file. A file with the same name in the `.crosspoint` folder works too. This removes only the passcode; your books, settings and reading positions stay as they are.
  - On Windows, file extensions are often hidden, so a file you name `reset-passcode.txt` may really be `reset-passcode.txt.txt`; the reader accepts that name, and `reset-passcode` with no extension, too.
  - On a Mac, TextEdit saves formatted text by default: choose **Format → Make Plain Text** before you save, and save it as `reset-passcode.txt`.
  - If the reader cannot delete the file (for example, the card is damaged or read-only), it still turns the lock off. Delete the file yourself before you turn the lock on again; until then the reader asks you to.
- **Or run the NovelKite setup page again** with the SD card in your computer, then put the card back in the reader and turn it on. This also turns the lock off, but it writes the language and Wi-Fi details from the setup page again. If you use the page's ZIP download option, your other settings go back to their defaults too.

You can then set a new passcode in **Settings → System → Passcode Lock**.

This is why the passcode is a privacy lock, not security: anyone with your SD card and a computer can turn it off, and can read the files on the card.
