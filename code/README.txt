TRAINING ACADEMY 3DS (version 1.1)
A gym app for Nintendo 3DS. Español: LEEME.txt

INSTALL
1. You need a 3DS or 2DS that can already run homebrew (guide: https://3ds.hacks.guide).
2. Pick one of the two; both read the same data:
   - bigtrain-1.1.cia: copy it to the SD card and install it with FBI. The app appears on the HOME Menu. The "iconos" folder
     has five more, which are the same app with a different icon. Install only one.
   - bigtrain.3dsx: copy it into the "3ds" folder on the SD card and open it from Homebrew Launcher.
3. Never delete or replace the 3ds/bigtrain folder: your workouts are there.
To change the language: Settings.

YOUR FILES (on the SD card, folder 3ds/bigtrain; created the first time you open the app)
File names and column headings are in Spanish.
- rutina.txt    Your routines and exercises. Edit them in the app or on a computer: see EDITING THE FILES.
- series.csv    Every set. Opens in Excel, Numbers or Google Sheets.
- maquinas.txt  How each machine is loaded and which weights it has. Shared by all profiles. Edit it in the app
                (START on a machine's set) or on a computer: see EDITING THE FILES.
- pesos.txt     The weights you saved with "Other weight". Shared by all profiles.
- hoy.txt       What you change in a workout just for that day.
- logros.txt    The achievements it has already shown you. They are earned from series.csv, not from this file.
- diario.csv    The diary.
- tiempos.csv   How long each workout takes.
- bloques.csv   How each block of your calisthenics days went.
- extras.csv    Exercises done through the day, from the Extras tab in the diary.
- ajustes.txt   Settings, with volume, language and rest time.
- copias        Backups made before each important change, plus one per month (the last three).

UPDATING OR REINSTALLING
Install the new version on top: your data is not touched. Don't delete the 3ds/bigtrain folder.
The app also keeps a backup of everything, for all profiles, in "Training Academy/datos.zip" at the root of the card. If you
ever open the app with no data and that backup is there, it offers to restore it. Keep a copy of that file off the card too.
In Settings you can back up right away and restore an earlier backup.

If the console turns off without leaving the app, the .csv files may have repeated lines: the last one counts. They tidy
themselves up the next time you exit with START.
You can edit the .csv files on a computer and put them back, separated by semicolons, commas or tabs. If the app doesn't
understand a line, it tells you and first saves the whole file as series-original.csv (or diario-original.csv,
tiempos-original.csv). It never deletes or changes those copies.
For dumbbells, the weight is the two added together.
If you rename an exercise in rutina.txt, its history stays under the old name. If you rename a routine, its days move to the
new name.

EDITING THE FILES
You never have to: everything can be done in the app. The notes inside these two files are in Spanish, and so are the words the
app looks for, so type them exactly as shown. Lines that start with # are notes or marks the app uses: leave them there.

rutina.txt: up to 12 workouts, with up to 12 exercises each.
   [Workout name]
   Exercise | type | sets | reps | RIR | note | kilos x reps for each set
   Example:  Bench press | barra | 3 | 8-12 | - | | 60x10 60x10 60x8
- Types: barra (barbell), maquina (machine), mancuernas (two dumbbells, weight added together), mancuerna (one dumbbell),
  kettlebell, disco (weight plate), prime (Prime machine), corporal (bodyweight), asistido (band or machine takes weight off).
- RIR is the reps you leave in the tank: - if you don't use it.
- The kilos for each set are optional. They only count until you have a result of your own.
- You can add more at the end, separated by |: tiempo (the reps are seconds), por lado (per side), or the bar and its weight
  (barra z 10).

maquinas.txt: one line for each machine.
   Exercise | type | weights | extra | empty | kilos | bars | drawing
- Exercise: the name, exactly as in rutina.txt.
- Type: placas (weight stack), polea (cable), discos (plates).
- Weights: the ones it has, separated by spaces (10 15 20), or how much they go up by (cada 2,5 means every 2.5).
- Extra: a small add-on weight, 0 if there is none. Empty: what the machine weighs with nothing on. It is shown, not added.
- Kilos: total, or lado if you log one side only.
- Bars, for plate machines: 1, or 2 if there is one below and one above.
- Drawing: declinado (decline press), triceps, prensa (leg press), cuadriceps (leg extension), femoral (leg curl), abductores
  (abductors), gluteos (glutes), jalon (pulldown), remo (row), pajaros (reverse fly), crunch, or - for none.

ROUTINES
The app comes with sample routines: change or remove them. On the workout list, at the bottom, "Create or edit routines". Up
to 12, with exercises from a catalogue of 207. Each has a card: how to do it, what it works and what to avoid. During a
workout, open the card with R on the map or with "?" on a set. Removing a routine or exercise doesn't erase what you've done.

CHANGING YOUR WORKOUT AS YOU GO
On the workout map, the + at the end adds an exercise, and Edit (Y) changes the ones you have. It counts only for that day:
when you finish, the app asks whether to save it to the routine. You can also do more sets than planned.

SETS AND REST
If + and - don't reach your weight, tap the number: "Other weight" opens a keypad and can save it for next time.
If you log a weight far above your best, the app asks first, in case it's a mistake.
Timed exercises have a stopwatch: five seconds to get in place, and any button stops it. You can correct the seconds before
saving them. Saving a set starts the rest: 90 seconds, changed with -15 and +15 on that screen. When you close the lid the
console sleeps, as with any game: time keeps counting, but there is no alert until you open it.

CALISTHENICS
A calisthenics day is built from blocks: EMOM, timed circuit or ladder. When each one ends, what you did is saved, and you
can correct it.

THROUGH THE DAY
In the Diary, the "Extras" tab is for anything you do on its own: push-ups, walking, mobility... Each tap adds up, and you can
undo or correct it. It counts in Progress and on the weekly card, but not towards records or "Your strength".

FINISHING
X on the map asks you to confirm, with a five-second countdown. If you don't answer, the workout goes on.

ERASING AND GOING BACK
In Settings, "Erase data". You have to hold the button, and finish any workout that is running first.
- Erase workouts: the sets and times of the open profile. Its routines, diary and settings stay.
- Start from scratch: everything, for all profiles. The app is like new.
It makes a backup before erasing; if it can't, it erases nothing. To undo it: Settings, Restore.

EXPORT
Choose what to take: weekly cards (pictures to send by chat), workouts, diary or everything. With the console and your phone
on the same Wi-Fi, point the camera at the code on the top screen or type the address. X opens the help. It stops when you
leave that screen.
The phone only sees what you chose. Your weight and notes are left out unless you tick their boxes, which always start off.
While the code is on screen, anyone on that Wi-Fi can open it.
Workouts come as three files: in Hevy's format, one meant for importing into Hevy (which only accepts the Strong app's
format), and one with muscle and type, for a spreadsheet. Importing into Hevy has not been checked yet.
"Everything" also includes an exact copy of your files.

YOUR STRENGTH
In Progress, X opens your strength month by month. The first month is 100 and the rest are compared with it, counting only
exercises you had done before. Y shows it by muscle. Timed exercises don't count.

MEDALS, ACHIEVEMENTS AND LEVEL
Beating a record for weight, reps or seconds earns a medal on the spot. Workouts, records and achievements give experience,
which raises your level and rank. In Progress, Y opens the achievements: your level, the general ones and those for each
exercise. What you had logged with earlier versions counts too.

MINIGAMES
From the main menu, or with X while you rest between sets: you get one that fits in the rest, and left and right change it.
When the rest ends, an alert sounds, the game closes and it's time for your set. START pauses. The physical test (X in
Minigames) is a set of 20-second trials and gives its score in kilos.
Y dresses your character: medals unlock prizes. Party (the last tile) is for several people on one console: Tug of war and
Blind hold, two at a time; Relay and Plate tower, 2 to 6 taking turns. Party saves nothing.
Records belong to each profile.

THEMES
In Settings, "Theme" changes the look of the app: the original, neighborhood gym, commercial gym, calisthenics park, home gym
or school gym. Each profile picks its own. The icon on the HOME Menu doesn't change with the theme.

MUSIC
Each part of the app has its own tune. Change the volume in Settings. If there is no sound, the file 3ds/dspfirm.cdc is
missing: create it once from the Luma3DS menu (L + Down + SELECT), Miscellaneous options, Dump DSP firmware.

PROFILES
On the main menu, SELECT opens the profiles (up to 6). The first keeps its files in 3ds/bigtrain and the others in
3ds/bigtrain/perfil2, perfil3... A new profile starts with a copy of the first one's routine. If you train together, SELECT
passes the turn during the workout. Removing a profile doesn't delete its folder.

CREDITS
The typeface is Fredoka, under the SIL Open Font License. The drawings and music are original.
