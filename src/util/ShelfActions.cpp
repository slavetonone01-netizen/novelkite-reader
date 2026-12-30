#include "ShelfActions.h"

#include <HalStorage.h>
#include <I18n.h>
#include <KOReaderDocumentId.h>
#include <Logging.h>
#include <ShelfStore.h>

#include "components/OptionPopup.h"
#include "sync/ReadingSessionLog.h"

namespace shelf_actions {
namespace {

enum Choice : int { CHOICE_FAVORITE, CHOICE_WANT, CHOICE_READING, CHOICE_FINISHED, CHOICE_CLEAR, CHOICE_COUNT };

uint32_t fileSizeOf(const std::string& path) {
  HalFile file;
  if (!Storage.openFileForRead("SHELF", path.c_str(), file)) return 0;
  const auto size = static_cast<uint32_t>(file.fileSize());
  file.close();
  return size;
}

// The cross-device id: KOReader's partial MD5, a few 1 KB reads.
std::string readDoc(const std::string& path) { return KOReaderDocumentId::calculate(path); }

}  // namespace

void showPopup(OptionPopup& popup, const std::string& path, const std::string& title, std::function<void()> onChanged) {
  shelves::ShelfEntry entry;
  const bool known = shelves::findEntry(path, entry);
  const char* options[CHOICE_COUNT] = {
      entry.favorite ? tr(STR_SHELF_REMOVE_FAVORITE) : tr(STR_SHELF_ADD_FAVORITE),
      tr(STR_SHELF_WANT_TO_READ),
      tr(STR_SHELF_READING),
      tr(STR_SHELF_FINISHED),
      tr(STR_SHELF_NO_STATUS),
  };
  int current = CHOICE_FAVORITE;
  if (entry.status == shelves::ReadStatus::WantToRead) current = CHOICE_WANT;
  if (entry.status == shelves::ReadStatus::Reading) current = CHOICE_READING;
  if (entry.status == shelves::ReadStatus::Finished) current = CHOICE_FINISHED;
  const bool favorite = entry.favorite;
  const uint32_t docSize = known ? entry.docSize : 0;
  popup.show(tr(STR_LIBRARY_TAB_SHELVES), title.c_str(), options, CHOICE_COUNT, current,
             [path, favorite, docSize, onChanged = std::move(onChanged)](const int choice) {
               const uint32_t size = fileSizeOf(path);
               shelves::DocId doc;
               if (size != 0 && size != docSize) doc = {readDoc(path), size};
               const int64_t now = readingSessionLog::clockNow();
               bool ok = false;
               switch (choice) {
                 case CHOICE_FAVORITE:
                   ok = shelves::setFavorite(path, size, doc, !favorite, now);
                   break;
                 case CHOICE_WANT:
                   ok = shelves::setStatus(path, size, doc, shelves::ReadStatus::WantToRead, now);
                   break;
                 case CHOICE_READING:
                   ok = shelves::setStatus(path, size, doc, shelves::ReadStatus::Reading, now);
                   break;
                 case CHOICE_FINISHED:
                   ok = shelves::setStatus(path, size, doc, shelves::ReadStatus::Finished, now);
                   break;
                 case CHOICE_CLEAR:
                   ok = shelves::setStatus(path, size, doc, shelves::ReadStatus::None, now);
                   break;
                 default:
                   return;
               }
               if (!ok) LOG_ERR("SHELF", "Cannot store shelf choice for %s", path.c_str());
               if (onChanged) onChanged();
             });
}

void noteSession(const std::string& path, const uint16_t pagesRead, const uint16_t maxProgressBp) {
  if (path.empty() || pagesRead == 0) return;
  shelves::noteSession(path, fileSizeOf(path), readDoc, pagesRead, maxProgressBp, readingSessionLog::clockNow());
}

void moveBook(const std::string& from, const std::string& to) { shelves::moveBook(from, to); }

}  // namespace shelf_actions
