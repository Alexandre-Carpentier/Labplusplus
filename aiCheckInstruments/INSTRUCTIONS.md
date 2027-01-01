## TASK: 

Target functionnality:  The construction of an instrument is separated in two part.
The view: Loaded by main_window/configcConfig.h/cpp.
The controler: Loaded by measurements/cMeasurementControler.h/cpp
The separation was a good first idea. But now it is difficulte to create a new instrument without editing a lot of files.
A lot of code is duplicated and large.

# GOAL
-Check files involves in the functionnality. Summurize what it is doing.

-Check for issues in the app code.
Agent must find bugs, race conditions, memory leaks, and common
logic pitfall.

-Agent must resume these issues in a table (conscise, with max 40 character long on the same line).

-Agent must propose simple refactor to improve design.

-Agent must provide a timestamp for the analyze,
and if previous analyze already performed.
Compared it to the previous analyze and provide a summary 
of the differences (to check what was already fixed).

-Agent must read only and don't do anything, or modifying current code base.
-At the end Agent edit a YEAR-MOUTH-DAY-HOUR-MINUTE-TIMEZONE.REVIEW.md file with the current analysis.

