# Engine utility functions

This guide covers selected helpers in `Projects/Skylicht/Engine/Utils` for application code. These utilities belong to the core runtime; they do not require editor targets or editor assets. Read [Setup.md](Setup.md) for application integration and [FirstInit.md](FirstInit.md) before loading data through the engine filesystem.

Examples assume the application's normal engine headers/PCH and `Skylicht`, `irr`, and appropriate `core`/`video` namespaces. Include the specific `Utils/...` headers shown below when they are not already available through your application headers.

## 1. Copy results returned through shared temporary strings

Many `CPath`, `CStringImp`, and `CRandomID` functions return `const std::string&` backed by the same global `g_tempString`. Wide-string helpers similarly reuse `g_tempWString`. Copy each result into an owned string before another utility call:

```cpp
#include "Utils/CPath.h"
#include "Utils/CRandomID.h"

std::string filename = CPath::getFileName("Models/Robot.fbx");
std::string id = CRandomID::generate(16);
// filename still contains "Robot.fbx".
```

Keeping a `const std::string&`, `auto&`, or `.c_str()` pointer to temporary storage can expose a later call's result or an invalidated buffer. Avoid passing several such calls as arguments to one expression. Shared storage also requires synchronization if accessed from multiple threads; copying alone does not make concurrent calls safe.

## 2. Resource paths with CPath

Include `Utils/CPath.h`. For a typical relative resource path:

| Call | Result |
| --- | --- |
| `getFileName("Models/Robot.fbx")` | `Robot.fbx` |
| `getFileNameNoExt("Models/Robot.fbx")` | `Robot` |
| `getFileNameExt("Models/Robot.fbx")` | `fbx`, without the dot |
| `getFolderPath("Models/Robot.fbx")` | `Models`, without the trailing separator |
| `replaceFileExt("Models/Robot.fbx", ".mat")` | `Models/Robot.mat` |
| `normalizePath("Models/Parts/../Robot.fbx")` | `Models/Robot.fbx` |
| `getRelativePath("Data/Models/Robot.fbx", "Data/Textures")` | `../Models/Robot.fbx` |

`getRelativePath(path, folder)` takes the target file first and the base folder second. When the implementation cannot establish a common first path segment, it returns the original path. Copy its result too, since that fallback can reference the input.

`normalizePath()` replaces backslashes and collapses parent segments using string operations. It does not resolve filesystem links or provide full platform path canonicalization. It does not check that the resulting resource exists. Several path helpers use fixed 512-character buffers without capacity checks; keep input and generated paths within those buffers, including the null terminator. Validate empty/root paths and unusual names separately before relying on these legacy helpers.

## 3. Text and UTF-8 with CStringImp

Include `Utils/CStringImp.h`. Prefer the string overloads when you do not need to manage a raw destination buffer:

```cpp
std::wstring wideText = CStringImp::convertUTF8ToUnicode("Hello");
std::string utf8Text = CStringImp::convertUnicodeToUTF8(wideText.c_str());
std::string key = CStringImp::toLower(std::string("MENU_PLAY"));

std::string message = "Hello, {name}";
CStringImp::replaceString(message, "{name}", "Player");
```

`replaceString()` modifies its first argument and replaces all matches. Supply a nonempty search string: the implementation does not guard against an empty search. `findStringInList()` performs an exact match and returns the first index, or `-1` when absent.

Narrow `toLower()`/`toUpper()` operate on individual bytes through the C character functions. Use them for suitable ASCII keys; they are not Unicode case folding for arbitrary UTF-8 text. The conversion helpers use the engine's wide-character implementation; verify non-BMP characters and malformed input on your target platforms rather than assuming a complete Unicode validation API.

Raw-buffer overloads such as `convertUTF8ToUnicode(src, dst)` and `convertUnicodeToUTF8(src, dst)` do not accept destination capacity. Allocate using `getUnicodeStringSize(src) + 1` wide characters or `getUTF8StringSize(src) + 1` bytes respectively, including the terminator. Other copy/concatenation/replacement templates also require the caller to provide sufficient storage.

## 4. Vector math with CVector

Include `Utils/CVector.h`.

| Function | Application use and behavior |
| --- | --- |
| `lerp(a, b, t)` | Blend positions; clamps `t` to `[0, 1]`. |
| `slerp(a, b, t)` | Blend direction vectors over an angle; provide normalized inputs. It does not clamp `t`. |
| `reflect(direction, normal)` | Reflect a velocity/direction; provide a unit normal. |
| `angle(a, b)` | Return radians; returns zero when either vector is too small. |
| `project(vector, onNormal)` | Component along a direction; returns zero for a near-zero target. |
| `projectOnPlane(vector, planeNormal)` | Remove the normal component; returns zero for a near-zero normal. |
| `isParallel(a, b)` | Test parallel or opposite normalized directions within a tolerance. |
| `quaternionToEuler(q)` | Convert orientation to Euler angles in radians. |
| `getQuaternionFromAxes(xAxis, yAxis, zAxis)` | Build orientation from an orthonormal basis. |

```cpp
core::vector3df velocity(3.0f, -2.0f, 1.0f);
core::vector3df groundNormal(0.0f, 1.0f, 0.0f);
core::vector3df groundVelocity = CVector::projectOnPlane(velocity, groundNormal);
// groundVelocity = (3, 0, 1).
```

Handle coincident/opposite directions explicitly when using `slerp()`: its implementation has no dedicated fallback for degenerate inputs. `angle()` does not clamp its computed cosine before `acosf`, so nearly parallel floating-point inputs can need additional handling in precision-sensitive code. Convert radians to the unit required by the receiving transform API before assigning Euler angles.

## 5. Keyed values with CInterpolator

Include `Utils/CInterpolator.h`. An interpolator stores entries sorted by `X` and samples linearly between neighboring entries:

```cpp
CInterpolator opacity;
opacity.addEntry(0.0f, 0.0f);
opacity.addEntry(0.2f, 1.0f);
opacity.addEntry(1.0f, 0.0f);
float alpha = opacity.interpolate(0.1f); // 0.5
```

Scalar sampling of an empty graph returns zero. Samples outside the stored X range return the first/last value. `addEntry()` returns false if an entry with the same X already exists; it does not overwrite that entry.

For vectors/colors, set the matching type (`Vector2`, `Vector3`, or `Color`), add values with the corresponding overload, and use `interpolateVec2()`, `interpolateVec3()`, or `interpolateColorf()`. `setType()` only records the layout; it does not convert existing entries. Put all channels for one X into one entry, since separate channel insertions at the same X collide. `clearGraph()` removes both sampled entries and Bezier control points.

## 6. Colors with CColor

Include `Utils/CColor.h`.

```cpp
video::SColor accent = CColor::fromHex("FF8800");   // Opaque RGB.
video::SColor overlay = CColor::fromHex("80FF8800"); // Alpha first: AARRGGBB.
```

Pass six or eight hexadecimal digits without `#`. Other lengths return opaque white. The implementation does not fully validate digits, so validate externally supplied color strings before parsing.

Check the actual gamma behavior before using the conversion names: `toSRGB()` applies `pow(channel / 255, 2.2)`, while `toLinear()` applies the inverse exponent `1 / 2.2`. Both preserve alpha and quantize RGB back into 8-bit channels. These are simple power curves, rather than the piecewise standard sRGB transfer function. Match the operation to your material/rendering pipeline to avoid applying gamma twice.

## 7. Durations and synchronized time with CDateTimeUtils

Include `Utils/CDateTimeUtils.h`. Use duration helpers for countdowns:

```cpp
int day, hour, minute, second;
CDateTimeUtils::getDateTimeBySecond(90061UL, day, hour, minute, second);
// 1 day, 1 hour, 1 minute, 1 second.
long timeout = CDateTimeUtils::getHourToSecond(2); // 7200 seconds.
```

`getDateToSecond()` multiplies a day count by 86400. Keep values within the platform's integer ranges; these helpers do not detect overflow.

`getSecondByDate(date)` counts calendar seconds from 1970; the explicit overload takes `(fromYear, month, day, years, hour, minute, second)`. Validate date fields yourself. `getDateBySecond()` uses `gmtime()` to return UTC, while `getTimeBySecond()` converts the date supplied by the engine/platform timer without timezone adjustment. Establish a timezone convention before comparing these values with remote timestamps; do not assume the wrappers perform timezone conversion.

After receiving an application-defined server timestamp in seconds, call `setServerTime(timestamp)`. `getServerTime()` returns that value plus whole elapsed seconds measured through `os::Timer::getTime()`. Before initialization, and after `unsetServerTime()`, it returns zero. This is a local estimate based on the application timer, with its pause/speed/wrap behavior; resynchronize according to application needs. It does not contact a server or compensate for network latency.

## 8. Temporary identifiers with CRandomID

Include `Utils/CRandomID.h`. `generate(len)` produces `len` lowercase hexadecimal characters using `os::Randomizer::rand()`. Choose a reasonable nonnegative length and copy the returned string immediately. The helper does not guarantee uniqueness or cryptographic randomness.

`hashID(key)` returns a decimal string derived from `std::hash<std::string>`. Hash collisions are possible, and results are not guaranteed stable across implementations/builds. Use an application-defined stable identifier scheme for persisted or network-visible identities.

## 9. Excel exports with CXMLSpreadsheet

Include `Utils/XMLSpreadsheet/CXMLSpreadsheet.h`. **CXMLSpreadsheet reads both `.csv` and `.xml` files saved/exported from Excel.** Select the loader explicitly:

| Excel export | Loader |
| --- | --- |
| CSV UTF-8, comma delimited (`.csv`) | `openCSV("Configs/Items.csv")` |
| XML Spreadsheet 2003 (`.xml`, SpreadsheetML with `Worksheet`, `Table`, `Row`, `Cell`, and `ss:` attributes) | `open("Configs/Items.xml")` |

Use the XML Spreadsheet export format expected by the parser; an arbitrary XML file is not necessarily a spreadsheet. These APIs do not load binary `.xls` or zipped `.xlsx` workbooks directly. CSV reads one table, while XML can contain multiple worksheets. Prefer UTF-8 CSV for non-ASCII data; the CSV loader recognizes and skips a UTF-8 BOM and uses a comma delimiter, so choose that export option rather than a locale-dependent semicolon delimiter.

```cpp
CXMLSpreadsheet spreadsheet;
if (spreadsheet.openCSV("Configs/Items.csv") && spreadsheet.getSheetCount() > 0)
{
	CXMLSpreadsheet::SSheet* sheet = spreadsheet.getSheet(0);
	if (!sheet->Rows.empty() && !sheet->Rows[0]->Cells.empty())
	{
		std::string firstValue = sheet->Rows[0]->Cells[0]->Value;
		// Copy/use firstValue in the application's configuration layer.
	}
}
```

For an XML export, replace `openCSV(...)` with `open("Configs/Items.xml")`. Initialize the engine device and mount the data archive or expose the loose file before either call. Paths here are illustrative application assets.

The spreadsheet owns all sheets, rows, and cells. Returned pointers remain borrowed until `clear()` or destruction. Call `clear()` before loading a replacement dataset; in particular, repeated `openCSV()` calls append rows to the first existing sheet.

Check row/column bounds before access. `getSheet()` and the row access inside `getCell()` do not perform bounds checks. Numeric `getCell(sheet, row, col)` uses zero-based positions in the stored row/cell vectors; do not confuse these with the source XML's one-based `ss:Index` coordinates, especially for sparse sheets. CSV cell `Type` is `String`, with numeric convenience fields populated by C numeric conversions; validate required values and schema in the application.

The related [CXMLTableData.h](../Projects/Skylicht/Engine/Utils/XMLSpreadsheet/CXMLTableData.h) adapter maps columns to `CObjectSerializable` properties. Keep its source sheet alive while using the adapter. Objects allocated by `fetchData()` belong to the caller and can be released with `freeData()`.

## Source references

Implementation is the authority for these helpers, including behavior that differs from header comments:

- [CPath.cpp](../Projects/Skylicht/Engine/Utils/CPath.cpp) and [CStringImp.h](../Projects/Skylicht/Engine/Utils/CStringImp.h): path extraction, fixed buffers, and templates.
- [CStringImp.cpp](../Projects/Skylicht/Engine/Utils/CStringImp.cpp): shared strings, UTF-8 conversion, and replacements.
- [CVector.cpp](../Projects/Skylicht/Engine/Utils/CVector.cpp) and [CInterpolator.cpp](../Projects/Skylicht/Engine/Utils/CInterpolator.cpp): math and sampling behavior.
- [CColor.cpp](../Projects/Skylicht/Engine/Utils/CColor.cpp), [CDateTimeUtils.cpp](../Projects/Skylicht/Engine/Utils/CDateTimeUtils.cpp), and [CRandomID.cpp](../Projects/Skylicht/Engine/Utils/CRandomID.cpp): color, time, and identifier behavior.
- [CXMLSpreadsheet.cpp](../Projects/Skylicht/Engine/Utils/XMLSpreadsheet/CXMLSpreadsheet.cpp): Excel XML/CSV loaders and cell lookup.
