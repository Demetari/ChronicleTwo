# Plunder & Lightning | Crew systems continuation
14 December 2026 • Working draft • No release number assigned

## Where the merge stands

Use [PL-0.0.0.16](https://drive.google.com/drive/folders/1vJD2ck0oWY36jqfXSuOp__106IOG2ycB) as the test reference. Its [change history](https://drive.google.com/file/d/1qu8VB7QgfiX3CPnP1wM2Tdg_FXNw9Yza/view?usp=drivesdk) records the initial 40-item weapon chain (429–468), Lightning following Plunder, and a town save and reload. These are earlier team observations. I did not run the Windows build. The [next snapshot](https://drive.google.com/drive/folders/1H4uKx_eqf_fmYI2XL5jGUVqcWG_PUYt1) is explicitly marked REJECTED_partial. Keep it isolated. Its notes on Wren’s pose and test buildings are leads for regression checks only.

The [merge plan](https://docs.google.com/document/d/1LGkQPS06obJNaY6XvKYNCr7J9WN-OcFT/edit?usp=drivesdk&ouid=104684543883516037709&rtpof=true&sd=true) identifies the local rea-pl-merge branch in C:\REA\build\CT-plmerge. The [systems scope](https://docs.google.com/document/d/1VYf9SYn1632iwM1Pbw4T2KHKXyF7m2hI/edit?usp=drivesdk&ouid=104684543883516037709&rtpof=true&sd=true) orders the gameplay work. The [later studio brief](https://docs.google.com/document/d/12qep3PsBacScqHJtJKcCCZ5uzSOqoy3dE5lPeYth67g/edit?usp=drivesdk) describes Vito’s tactical RPG and leaves its build unknown. This track follows the PC merge documents. The decisions register cited in the [draft lore](https://docs.google.com/document/d/18s_rQqrA0rRBILeaKgl8udgkkVR-DPkA/edit?usp=drivesdk&ouid=104684543883516037709&rtpof=true&sd=true) was not located. Preserve the 3D art direction. Crew.html is a menu test with no world art.

## Try the crew trial

Open Crew.html offline. Select Port ally, assign Oddny, choose Defend and allow supply use. Toggle Crew wounded and Supplies aboard. Oddny asks for a tonic when both are checked and intercepts the threat when supplies run out. Swap Oddny with Plunder, save, reset and restore. The orders travel with Oddny. Browser saves depend on local storage and are separate from game saves.

The C++17 module starts with Plunder alone. The browser trial pre-recruits Wren Saltmarsh, Bramble and Oddny Thrane to expose reserve swaps. Wren follows the .16 changelog. Bramble and Oddny are draft names. Abilities, equipment families, starting orders, and allowing Plunder to sit in reserve are trial choices. Lightning remains a separate pet. No roster member consumes an enemy slot.

## Next work in dependency order

1. **Weapon regression.** Verify equip, synthesis, growth branches and save recovery independently. Keep breakage off by default. Test zero durability and repairs in both modes. The reported equip check leaves these outcomes open.
2. **Crew integration.** Bring the original crew module into the working source checkout behind an off-by-default option. Bind a persistent crew instance to each save. For an older save seed Plunder, then recruit only unlocked crew. Resolve member IDs to available original actors before committing a swap. Stage the change on a copy, transfer control and camera once, and roll back on missing actors. Verify town → dungeon → swap → town → reload with exactly one Lightning. Confirm Wren’s base pose and equipment after every transition.
3. **Two allies.** Each update gathers live targets, calls decide for slots 1 and 2, validates reachability and resolves supply requests in slot order against one inventory. Hold suppresses all actions. Focus waits if no mark exists. Defend needs a threat to the lead. Free uses the nearest valid enemy. Test two wounded allies with one tonic, lost targets, blocked paths and leader changes. The module returns intentions only. Movement, combat, prompts and item spending still require engine code. Preserve friendly fire. Scope says 40 enemies per floor while the build log reports 104 placed. Leave engine limits unchanged and measure active versus placed counts before tuning.
4. **Chart of the Seas.** First test a Bramble leap node purchased with an existing inventory item. Debit once, persist by member ID, switch to reserve and back, then traverse a gap. Reject repeat purchases and failed debits without losing items.
5. **Raising.** Use one original island and a single dungeon reward that grants a house part. Place the house, assign a resident, satisfy one location request and reload. Require a visible resident and persistent collision. Check time and progress scheduling separately from the house assignment. The rejected snapshot did not establish a visible resident.
6. **Unified menus.** Connect Items, Weapons, Party, Chart, Raising and Map to the same save. Exercise controller focus, cancel and return after changing the lead. Keep the separate monster milestone, voice playback, texture defects, co-op and class work open. No milestone is promoted by this trial.

## Build and verification

From this directory run the following with assertions enabled.

```sh
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined test.cpp -o crew-test
node menu_test.js > sample.txt
./crew-test --stdin < sample.txt
```

The native tests passed, including all 24 ordered formations, rejected inputs and save round trips. The Node test uses simulated controls. Its save loaded and re-serialized identically in C++. Run python browser_test.py with Playwright and its Chromium installed for the separate layout check. Browser rendering was unverified here.

PLC1 stores three integer slots (-1 for vacant allies), then joined, order and item permission per member in the fixed order Plunder, Wren, Bramble, Oddny. Order values are 0 focus, 1 free, 2 defend and 3 hold. Version this format before expanding the roster. Only the browser trial requires all four members unlocked. Neither the menu nor the tests write any game files.
