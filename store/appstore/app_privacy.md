# App Store App Privacy and export compliance: drafted answers

These answers follow what the code does: the app makes no connection to the internet (`tools/ci/check_no_network.py`).
The profiler, off in the App Store version, listens on the local network only (`docs/profiling.md`).

## App Privacy

| Question | Answer |
|---|---|
| Do you or your third-party partners collect data from this app? | **No, we do not collect data from this app** |
| Tracking | None. No IDFA, no App Tracking Transparency prompt |
| Privacy policy URL | `en-AU/privacy_url.txt` |

The label shown on the store is **Data Not Collected**. It still holds with the second board's list of people and with dictation:

| Feature | Why it is not collection |
|---|---|
| People list and Observations entries | Names are in `people.jsonl` and the `person` table on the device only. An entry holds a person's id, never the name. They are not in a log's journal or in the setup file, there is no export of the list, and a shared log writes initials by default. Forget removes a name from the device. The app sends nothing (`tools/ci/check_no_network.py`) |
| Dictation | Microphone and speech recognition, on the device (`requiresOnDeviceRecognition`; Android's on-device recogniser). The sound is not recorded and no sound or text is sent. `Info.plist.in` holds the two usage texts |
| Profiler | Off in the App Store version until a person turns it on from the hidden Developer page. A computer on the same network reads times and data about the device. The developer receives nothing unless it is the developer's own computer, and no log, no note and no name of a person in them is sent |

## Privacy manifest (`PrivacyInfo.xcprivacy`, task 11.2)

| Key | Value |
|---|---|
| `NSPrivacyTracking` | false |
| `NSPrivacyTrackingDomains` | empty |
| `NSPrivacyCollectedDataTypes` | empty |
| `NSPrivacyAccessedAPITypes` | One entry per category that the symbol scan of the build finds: file timestamp (C617.1, 3B52.1), system boot time (35F9.1), disk space (E174.1, the setup store checks for room before it writes) and user defaults (CA92.1, used by Qt's iOS integration). `verify_app.sh` fails when a category it finds is not declared (PR #140) |

## Export compliance

| Question | Answer |
|---|---|
| `ITSAppUsesNonExemptEncryption` in `Info.plist` | false (set today) |
| Encryption in the app | None of its own. Files at rest use iOS Data Protection, the operating system's encryption |
| Documentation to upload | None |
