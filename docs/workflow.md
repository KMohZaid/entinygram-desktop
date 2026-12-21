# workflow

how work on entinyGram Desktop goes: where things live, what to do for a change, how to commit, what is not saved yet. the rules are in `AGENTS.md`, the recipes in `docs/skills/`. this file puts them in order.

## initial beta state

update this section when any of it changes.

| what | state |
| --- | --- |
| base | telegram desktop v7.4.6, commit in `upstream-commit` |
| root repository | branch `master`, `origin` is `entinyGram/desktop` |
| patch stack | 176 applied patches in `series`, the last 15 are the beta 3 feature patches, split by feature |
| export | `bun run export` writes the stack to `patches/entiny/` and `series` |
| build | beta 3 was compiled for windows x64 release and started once with an empty workdir. most fork features still need testing in the app |

**nothing is on github until the root repository is committed and pushed.** `worktree/` is ignored, so the stack is saved only through `patches/` and `series`. export after every stack change, then commit them.

The initial beta ends with `entiny/initial_beta_snapshot.patch`. It captures the tracked worktree changes at the time of the first export. To reproduce that export while those changes are still unstaged, run `bun run export --include-worktree`. After moving the changes into the patch stack, use the regular export.

## two repositories

| | root | `worktree/` |
| --- | --- | --- |
| what | the fork: code, docs, scripts, brand | clone of tdesktop holding the stgit stack |
| branch | `master` | `entinygram` |
| remotes | `origin`: `entinyGram/desktop` | `origin`: `entinyGram/desktop`, `upstream`: `telegramdesktop/tdesktop` |
| changes are recorded with | `git commit` | `stg new`, `stg refresh` |
| push | on approval | never. its `origin` is the same repository, a push would add the whole tdesktop history |

`upstream` in `worktree/` has a real push url. never push to it.

## what is where

| path | content | in the root repository |
| --- | --- | --- |
| `src/fork` | fork c++ code, one folder per area, seen by stock as `"entiny/..."` | yes |
| `src/fork/config` | all toggles | yes |
| `src/fork/settings` | entinyGram settings pages | yes |
| `src/fork/lang` | uk and ru strings | yes |
| `src/res/brand` | logo, brand and theme generators | yes |
| `docs/skills` | recipes | yes |
| `scripts` | link, export, translation check, icons | yes |
| `patches`, `series` | the exported stack and `patches/lib_ui/lib_ui.patch`, never edited by hand | yes |
| `FEATURES.md` | user-facing feature list | yes |
| `changelogs` | desktop release notes when available | yes |
| `PORTING.md` | done and not done, compared with the android app | no, local only |
| `worktree` | stock code with our patches | no |
| `worktree/out` | build output and the user's logged-in profile. never delete | no |
| `Libraries`, `ThirdParty` | build dependencies from the prepare step | no |

english strings are the exception: they sit in `worktree/Telegram/Resources/langs/lang.strings` and belong to patches.

## first run on this machine

```bash
bun install
bun run setup
```

`setup` links `src/fork` into the worktree as `Telegram/SourceFiles/entiny`, `src/res/brand/assets` as `Telegram/Resources/entiny` and `docs/skills` into `.claude/skills`. it needs an existing `worktree/`.

the app icons and logos are not in the patches: they live in `src/res/brand/assets`, are committed to the root repository and reach the build through the link. `bun run brand` rewrites them from `logo.svg`.

## restore on a new machine

`[INFERENCE]` never run yet. only the patch files themselves are checked: every export rebuilds the exact tree of the stack from the base.

from the root of a fresh clone, in git bash:

```bash
git clone https://github.com/telegramdesktop/tdesktop.git worktree
cd worktree
git remote rename origin upstream
git checkout -b entinygram "$(tr -d '[:space:]' < ../upstream-commit)"
git submodule update --init --recursive
stg init
while read -r entry; do stg import --mail --name "entiny__$(basename "$entry" .patch)" "../patches/$entry" || break; done < ../series
git -C Telegram/lib_ui apply ../../../patches/lib_ui/lib_ui.patch
cd ..
bun install
bun run setup
```

the last `git apply` puts the fork font hooks into the `lib_ui` submodule, which the stack cannot hold.

`PORTING.md` and the build dependencies do not come with the clone.

## one change, start to finish

| step | do | approval | details |
| --- | --- | --- | --- |
| 1. look | check `FEATURES.md`, `PORTING.md`, stock settings and `src/fork` for what exists | no | `craft` |
| 2. plan | say what will change, in a few lines | yes | `AGENTS.md`, hard rules |
| 3. code | toggle off by default, logic in `src/fork`, small hook in stock, new files in `Telegram/CMakeLists.txt` | covered by the plan | `craft`, `settings` |
| 4. strings | english, ukrainian, russian | no | `translation` |
| 5. check | see below | no | |
| 6. notes | `FEATURES.md`, `PORTING.md`, draft in `changelogs/unreleased.md` | no | `changelog` |
| 7. patch | one feature, one patch | yes, each command that changes git or stg | `patches` |
| 8. export | `bun run export` | no | below |
| 9. root commit | `patches/`, `series`, fork code and docs of the same feature | yes | below |
| 10. push | root repository only | yes, separately | below |

a build is not a step of this list. it happens only when the user asks.

### checks

```bash
bun run check-translations
git -C worktree diff --check
```

there is no lint script on desktop. the android command `lint-patches` does not exist here.

## patches

the recipe, shared files and the author line are in the `patches` skill. useful read-only commands, from `worktree/`:

| question | command |
| --- | --- |
| what is in the stack | `stg series` |
| which patch is on top | `stg top` |
| what a patch changes | `stg show <patch>` |
| which patches touch a file | `stg patches -- <path>` |
| anything uncommitted | `git status --short --ignore-submodules` |

- a fix goes into the patch that owns the code, not into a new patch on top.
- for a lower patch with a clean tree: `stg goto <patch>`, stage, `stg refresh --index`, `stg push -a`.
- `stg refresh --index -p <patch>` `[INFERENCE]` not run here yet, check `stg series` and `git status` after it.
- `stg undo` reverts the last stg command. it changes the stack, so ask first.
- new fork code and the patch that calls it go together: step 7 without steps 8 and 9 leaves the two repositories out of sync.

## export

```bash
bun run export
```

run it after every `stg new`, `stg refresh`, rebase or other stack change. never run `stg export`.

| it does | detail |
| --- | --- |
| writes | `patches/entiny/<name>.patch` for `entiny__<name>`, and `series` in stack order |
| checks | applies the new patches to the base in a temporary index and compares the tree with the stack. on a mismatch nothing is written |
| writes | `patches/lib_ui/lib_ui.patch`, the uncommitted diff of the `worktree/Telegram/lib_ui` submodule, checked against a temporary index. stack patches cannot hold submodule content |
| removes | `.patch` files that are no longer in the stack |
| refuses | unapplied patches, commits above the base that are not patches |
| leaves out | uncommitted changes in `worktree/`, it warns about them |

it changes no branch, stack or working file. the check adds loose objects to `worktree/.git`.

`.gitattributes` keeps patch files byte for byte. do not remove it.

## root commits

format:

```
[privacy] quote protected messages in other chats
- fork helper that puts the quote into a chat draft
- uk and ru strings
- feature list line
```

| part | rule |
| --- | --- |
| subject | `[area] short lowercase sentence` |
| area | one word: `chat`, `media`, `ui`, `settings`, `privacy`, `ai`, `proxy`, `accounts`, `calls`, `translator`, `notifications`, `premium`, or `docs`, `ci`, `build`, `rebase`, `release` |
| body | one `- ` line per change, terse, no trailing period |
| never | `Co-Authored-By` or other attribution lines, conventional commits |
| size | one feature per commit |

after approval, from the root:

```bash
git status --short
git add -- <your paths>
git diff --cached --stat
git commit -F <message file>
```

keep the message file outside the repository.

before committing, check that the staged files hold no telegram api id or hash, no logs and nothing from `tdata`. add paths one by one: other work may be lying around.

## push

only the root repository, only after a separate approval:

```bash
git push origin master
```

one approval is one push. never open pull requests or issues upstream. every `gh` command passes `--repo entinyGram/desktop`.

## build

only on request. commands and traps are in the `gotcha` skill. in short:

- check that no `entinygram.exe` is running, ask the user to close it.
- the api id and hash come from `TG_API_ID` and `TG_API_HASH`.
- never clean `worktree/out`.
- test with a fresh `-workdir <empty folder>`.

after a build with errors, fix each error in the patch that owns it.

## new telegram desktop release

its own change, never mixed with features: see the `rebase` skill.

## open decisions

ask the user, do not pick one yourself.

| question | why it matters |
| --- | --- |
| author of two patches | `entiny__temporary_outdated` and `entiny__libwebp_cmake` carry the nickname in the author name. fixing it changes the stack |
| `PORTING.md` | ignored by git on purpose, so it exists on one machine only |
