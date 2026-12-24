#pragma once

// The setup page writes /.crosspoint/setup-check.json (each file it is about
// to write, with its size) before its settings files. A card taken out of the
// computer without ejecting can lose some of those writes; checking the sizes
// at start-up lets Home say so instead of losing the Wi-Fi or settings quietly.
namespace setup_check {

// Compares the listed files with their sizes, then removes the check file so
// a later change by the reader is not mistaken for a broken setup. Call once
// at boot, before the settings and Wi-Fi files are loaded (loading can resave
// them). Returns true when the setup page ran since the last start.
// Format (shared with the setup page): {"files":{"/.crosspoint/<name>":<bytes>}},
// at most 1 KB, paths under /.crosspoint/ only.
bool verify();

// Whether verify() found a missing or cut-short file this start.
bool incomplete();

}  // namespace setup_check
