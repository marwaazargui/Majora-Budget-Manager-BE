# Applying the patch zips and uploading to GitHub

The work is delivered as four zip files. Each one contains files **at their final
position inside the repository**, so "patching" simply means: unzip into the
repository folder, say "yes to all" when asked to overwrite, then commit.

| Order | Zip | Adds |
|---|---|---|
| 0 | `00-base-setup.zip` | root `CMakeLists.txt`, `.gitignore`, README, shared `Expense.h` + `Validation`, test helper, sample data, this guide |
| 1 | `01-person1-expense-csv.zip` | `ExpenseManager`, `CsvManager`, tests |
| 2 | `02-person2-analytics-budget.zip` | improved `Analytics`, `BudgetManager`, `CategoryManager`, new `SettingsStorage`, real tests |
| 3 | `03-person3-api-frontend.zip` | `ApiService`, `ReportManager`, `Serializer`, `JsonUtil`, Crow server, React website, tests |

Zip 3 needs zips 0-2 (the API uses all the other modules); zips 1 and 2 only need zip 0.

---

## Step 0 - Get the repository on your computer

```bash
git clone https://github.com/<your-user>/<your-repo>.git
cd <your-repo>
git pull
```

No repository yet? On github.com click **New repository**, name it, leave it empty,
then in the folder that holds your project:

```bash
git init -b main
git remote add origin https://github.com/<your-user>/<your-repo>.git
```

> **Where is the repository root?** It must be the folder that directly contains
> `src/`, `include/` and `tests/`. If your project sits inside a sub-folder such as
> `Majora Jatinder part/`, move its contents up one level first.

> **Teammates already pushed code?** Run `git pull` first. If their files have the same
> names as the ones in the zips, review the differences (`git diff`) instead of
> blindly overwriting.

## Step 1 - One-time cleanup of the old Person 2 code (do this BEFORE unzipping)

This fixes the `EXPENSE.h` / `Expense.h` capital-letters problem (it breaks the build on
Linux and macOS) and removes build junk (`out/`, `.vs/` = 24 MB) from the repository.

```bash
git checkout -b chore/cleanup

# rename in two steps, because Windows ignores capital letters
git mv include/EXPENSE.h include/Expense_tmp.h
git mv include/Expense_tmp.h include/Expense.h

# remove build folders and the old demo "test"
git rm -r -q --cached out .vs        # (an error here is fine if they were never committed)
rm -rf out .vs                       # Windows PowerShell: Remove-Item -Recurse -Force out, .vs
git rm -q tests/test_main.cpp

git commit -am "Cleanup: fix Expense.h file name case, remove build artefacts"
```

## Step 2 - Apply each zip on its own branch

Repeat these steps for zip 0, then 1, then 2, then 3 (replace the names):

```bash
git checkout main && git pull
git checkout -b feature/base-setup        # zip 0: base-setup, zip 1: person1-expense-csv,
                                          # zip 2: person2-analytics-budget, zip 3: person3-api-frontend
```

1. Unzip the file **into the repository root** and choose "Replace / overwrite all".
   - Windows: right-click the zip -> *Extract All...* -> pick the repository folder.
   - macOS / Linux: `unzip -o ~/Downloads/00-base-setup.zip -d .`
2. Check what changed - only the files listed in the table above should appear:
   ```bash
   git status
   ```
3. Build and test (see README):
   ```bash
   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
   ```
4. Commit and upload:
   ```bash
   git add .
   git commit -m "Add base setup"          # use a message that fits the zip
   git push -u origin feature/base-setup
   ```
5. On github.com open the repository -> **Compare & pull request** -> **Create pull request**
   -> after a teammate reviews it: **Merge pull request**.

For step 1 of the cleanup (Step 1 above) do the same: `git push -u origin chore/cleanup`, open a
pull request and merge it **before** zip 0.

> Fast path for a single person doing everything: skip the branches, stay on `main`, apply
> zips 0 -> 3 one after another with a commit after each, then `git push origin main`.

## Step 3 - Check everything works together

After zip 3 is merged:

```bash
git checkout main && git pull
cmake -S . -B build && cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cp data/sample/*.csv data/
./build/bin/expense_server          # terminal 1
cd frontend && npm install && npm run dev   # terminal 2 -> http://localhost:5173
```

## Troubleshooting

| Problem | Fix |
|---|---|
| `fatal: pathspec 'include/EXPENSE.h' did not match` | the header is already named `Expense.h` - skip the two `git mv` lines |
| `git push` asks for a password and fails | GitHub no longer accepts passwords: sign in with GitHub Desktop / `gh auth login`, or use a personal access token |
| `rejected ... fetch first` | someone pushed before you: `git pull --rebase`, then push again |
| CMake cannot download rapidcsv/Crow/Asio | needs internet and Git on the first configure; check your proxy / firewall |
| Build says `Expense.h: No such file` | zip 0 was not applied, or the repository root is the wrong folder |
| Website shows "Cannot reach the server" | `expense_server` is not running, or run it from the repository root so it finds `data/` |
| Port 18080 busy | start with `--port 18081` and change the port in `frontend/vite.config.js` |
