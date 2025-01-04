#!/bin/bash
# #!/bin/bash -x ### Execute a specific script while printing each command before executing it
# Title: Ashers Toggle Plus
# Author: Asher Simcha
# Additional Authors: Kerry for antiX
# Additional Authors: anticapitalista for antiX
# Additional Authors: secipolla for antiX
# Additional Authors: dolphin oracle for mx linux version 17
# Additional Authors: fehlix
# Additional Authors: 
# Filename: ashers_toggle
# Original_Filename: conkytoggle.sh
# Original_Filename: conkytoggleflux.sh
# Description: Toggles any program ON/OFF. With only one instance running
# Additional_Notes: Version 3.06 added kill so if a program is running kill the program.KILL
# Additional_Notes: Version 3.08 adds function Created_By adds it to Help, Examples, and License.
# Additional_Notes: Version 3.08 adds function Original_Authors to display to the screen.
# Additional_Notes: Version 3.08 adds function DisplayHeader
# Additional_Notes: Version 3.08 adds function DisplayStarLine
# Additional_Notes: Version 3.08 updates functions Version, Examples, Help, License
# Additional_Notes: Version 3.09 Updates Code Compliance
# Additional_Notes: Version 3.11 Added ability to call long names
# Additional_Notes: Version 4.01 Added option -O and -S -O Always On Top -S is special name if start up name is different
# Additional_Notes: Version 4.02 Added functions Start Fullscreen,Hidden, and Below others.
# Additional_Notes: Updates Version to 25.01 
# Version: 4.02
VERSION="25.01"
# Date: 11-13-2023
# Last_Modified: December 2022 
# Last_Modified: Sun December 10, 2017
# Last_Modified: December 2022
# Last_Modified: Wed 10-25-2023
# Last_Modified: Tues 10-31-2023
# Last_Modified: Wed 11-01-2023
# Last_Modified: 11-13-2023
# Last_Modified: 12-23-2023
# Last_Modified: 02-01-2024
# Last_Modified: 03-10-2024
# Last_Modified: 03-10-2024
# Last_Modified: 04-04-2024
# Last_Modified: 05-09-2024
# Last_Modified: 12-23-2024
# Last_Modified: 12-24-2024
# Last_Modified: 12-25-2024
# Last_Modified: 12-26-2024
# Last_Modified: 01-04-2025
# Last_Modified: 
# Source: 
# Additional_Sources: 
# License: 
# Additional_Licenses: 
# Credits: 
# Additional Credits: 
# Additional Credits: 
# Audio_Location: 
# Location_of_the_Video: 
# Embed_YouTube: 
# Website_For_Video: 
# Start_Time: 
# Parent_File: 
# Sibling_File: 
# Sibling_File: 
# Child_File: 
# Child_File: 
# Linkable: 1
# Display_Links: 1
# Display_Code: 1
# Visible: 1
# Article: 
# SPECIAL NOTES:
# 
# When running shellcheck
# use the --exclude SC2016
# else $Program_Awk will show up with a warning
# replace $Program_Awk with just awk and now issue with shellcheck but Security Risk goes up!
# That is why I talk about the exclusion here.
# 
# Original Filename:      conkytoggleflux.sh
# Original Purpose:       toggle conky on/off from fluxbox menu
# Authors:       Kerry and anticapitalista, secipolla for antiX
# Authors:       modified for mx linux version 17 by dolphin oracle
# Latest change: Sun December 10, 2017.
################################################################################
# Adjusted by fehlix, December 2022 
################################################################################
# Latest change: Wed 10-25-2023
# Authors:      modified for ashersprograms.com by Asher Simcha
# Latest change: Tues 10-31-2023
# Latest change: Wed 11-01-2023
# Latest change: Mon 11-13-2023
# Authors:      modified for ashersprograms as a toggle for any application

# NOTES by Ashersprograms: The original program was designed to toggle just one program and now the program will toggle any program that is your executable path.

#   Exit Codes
#   0 = Program was turned on
#   1 = Program was turned off
#   2 = Abnormal Exit
# 
# Example of running the program
# 
# ashers_toggle.sh 
### This will toggle conky. 
# 
# ashers_toggle.sh -p asherstint
### This will toggle a Desktop Application named asherstint
# 
# ashers_toggle.sh -p todo_list -n
### This will only start the program but make sure only one instance of the program is running.

DEBUG=0 # NO turn DEBUG off. This can be changed in CLI options
DEBUG=1 # Yes turn DEBUG on

PROGRAM=conky

Company_Name="ashersprograms.com"
Company_Name_Proper="Ashers Programs.com"
PROGRAMS_NAME="ashers_toggle.sh"
Programs_Name_Proper="Ashers Toggle.sh"
Website_Location="https://$Company_Name/?program=asherstoggle"

# reasons for variableizing all programs
# #1 Security: Less likely that a user can use $USER/bin/ to change the output of the program
# #2 Display in a quick look at the programs being used
# #3 Easy to change is your using /bin/* instead of /usr/bin/*
# #4 Easier to search for.
Program_Awk="/usr/bin/awk"
Program_Clear="/usr/bin/clear"
# Program_Echo="/usr/bin/echo"
Program_Grep="/usr/bin/grep"
Program_Killall="/usr/bin/killall"
Program_Mktemp="/usr/bin/mktemp"
Program_Pgrep="/usr/bin/pgrep"
Program_Ps="/usr/bin/ps"
Program_Rm="/usr/bin/rm"
Program_Sed="/usr/bin/sed"
Program_Sh="/usr/bin/sh"
Program_Sleep="/usr/bin/sleep"
Program_Tr="/usr/bin/tr"
Program_Wmctrl="/usr/bin/wmctrl"

# Internal Variables do NOT change
Default=1 # The Default program is being used otherwise the option -p was chosen.
NoKill=0 # This option is if you do not want to Kill the program and Just start it up
KILL=0 # This option if the program is running kill the program.
Special_Name="" # This is the variable if -p is like /usr/bin/NAMEOFPROGRAM then SN would be like NAMEOFPROGRAM(Find this name to kill)
Activate_Special_Name=0 # this is 1 if the user actives the -s (special name)
Arguments="" # This is the variable where post arguments are stored
Activate_Arguments=0 # this is 1 if user actives the option -a (post arguments)
Abnorman_Exit=0
ALWAYSONTOP=0 # after the program has started to have it always on top
Always_On_Top_Special_Name=0
START_FULLSCREEN=0
START_HIDDEN=0
START_BELOW_OTHERS=0
START_STICKY=0

# START OF FUNCTIONS
function normalize() { # no output because the output is the function.
    printf "%s\n" "$1" | $Program_Tr '[:upper:]' '[:lower:]' | $Program_Tr -d "[:punct:]" | $Program_Tr -d ' '
}
function CheckOnceMore(){
    local ProgramOnTop="$1"
    mapfile -t output < <($Program_Wmctrl -l)
    local Pass=0
    local lineCompare=""
    local WindowId=""
    ProgramOnTop=$(normalize "$ProgramOnTop")
    for thisprogram in "${output[@]}"; do
        thisprogramProper=$(printf "%s\n" "$thisprogram" | $Program_Awk '{for (i=4; i<=NF; i++) printf "%s%s", $i, (i<NF ? OFS : ORS)}')
        WindowId=$(printf "%s\n" "$thisprogram" | $Program_Awk '{print $1}')
        lineCompare=$(normalize "$thisprogramProper")
        if [[ "$lineCompare" == "$ProgramOnTop" ]]; then
            printf "%s" "$WindowId"
            Pass=1
        fi
        if [ "$Pass" -eq 1 ]; then
            continue
        fi
    done
    if [ "$Pass" -eq 0 ]; then
        printf "";
    fi
}
function GetWindowID(){
    # Use wmctrl to list windows, grep to find your window, and cut to extract the window ID
    local ProgramOnTop
    local WindowId
    ProgramOnTop="$1"
    # Use wmctrl to list windows, grep to find your window, and cut to extract the window ID
    WindowId=$($Program_Wmctrl -l | $Program_Grep "$ProgramOnTop" | $Program_Awk '{print $1}') # this will pass so I turned the programs into variables
    if [ -z "$WindowId" ]; then # nothing was found
        [ "$DEBUG" -eq 1 ] && printf "Window is NOT found check again %s\n" "$LINENO"
        WindowId=$(CheckOnceMore "$ProgramOnTop")
    fi
    if [ -n "$WindowId" ]; then
        printf "%s" "$WindowId"
    else
        printf ""
    fi
}
function Start_Sticky(){
    local WindowId
    WindowId="$1"
    $Program_Wmctrl -i -r "$WindowId" -b add,sticky
}
function Start_Fullscreen(){
    # here is the issue what about multiple outputs......
    # each command must be given on separate lines.
    local WindowId
    WindowId="$1"
    $Program_Wmctrl -i -r "$WindowId" -b add,maximized_vert,maximized_horz
}
function Start_Hidden(){
    local WindowId
    WindowId="$1"
    $Program_Wmctrl -i -r "$WindowId" -b add,hidden
}
function Always_Below_Other_Windows(){
    local WindowId
    WindowId="$1"
    $Program_Wmctrl -i -r "$WindowId" -b add,below
}
function Always_On_Top(){
    local WindowId
    WindowId="$1"
    $Program_Wmctrl -i -r "$WindowId" -b add,above
}
function exit_abnormal(){  # Function: Exit with error.
    [ "$DEBUG" -eq 1 ] && printf "function exit_abnormal line: %i\n" "$LINENO"
    Abnorman_Exit=1
    Help
    exit 2
}
function launch_conky(){
    [ "$DEBUG" -eq 1 ] && printf "function launch_conky line: %i\n" "$LINENO"
    local Conky_Temp
    Conky_Temp=$($Program_Mktemp --tmpdir="${XDG_RUNTIME_DIR:-/tmp}" conky-startup.sh.XXXXXXXXXXXX)
    $Program_Sed -e 's/^[[:space:]]*sleep.*/sleep 1s/' "$HOME"/.conky/conky-startup.sh > "$Conky_Temp"
    $Program_Sh "$Conky_Temp"
    $Program_Rm "$Conky_Temp"
}
function autostart_off(){
    [ "$DEBUG" -eq 1 ] && printf "function autostart_off line: %i\n" "$LINENO"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $Program_Sed -i -r s/Hidden=.*/Hidden=true/ "$HOME"/.config/autostart/conky.desktop
    fi
}
function autostart_on(){
    [ "$DEBUG" -eq 1 ] && printf "function autostart_on line: %i\n" "$LINENO"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $Program_Sed -i -r s/Hidden=.*/Hidden=false/ "$HOME"/.config/autostart/conky.desktop
    fi
}
function Debugging(){
    [ "$DEBUG" -eq 1 ] && printf "function Debugging line: %i\n" "$LINENO"
    DEBUG=1
}
function DisplayStarLine(){
    [ "$DEBUG" -eq 1 ] && printf "function DisplayStarLine line: %i\n" "$LINENO"
    printf "******************************************************\n"
}
function DisplayHeader(){
    [ "$DEBUG" -eq 1 ] && printf "function DisplayHeader line: %i\n" "$LINENO"
    DisplayStarLine
    printf "*********** %s **********************
*********** %s *************************
*********** Version: %s ****************************\n" "$Company_Name_Proper" "$Programs_Name_Proper" "$VERSION" 
    DisplayStarLine
}
function Examples(){
    [ "$DEBUG" -eq 1 ] && printf "function Examples line: %i\n" "$LINENO"
    $Program_Clear
    DisplayHeader
    printf "Syntax: %s [-a[Post Arguments]|d|e|g|h|k|n|o|p[ProgramsName]|s[SpecialName]|v]
    
    # Displays this Example Section
    %s -e
    
    # Display the Help file
    %s -h
    
    # Display the License
    %s -l
    
    # Display original authors list
    %s -o
    
    # Display the Version information
    %s -v
    
    # Toggle Conky on and off (default with no parameters)
    %s
    
    # Toggle a the program Synergy
    %s -p synergy
    
    # Toggle a desktop application named asherstint
    %s -p asherstint
    
    # Start a desktop application Only, run only one instance of the program:
    %s -n -p mx-tools
    
    # Start a desktop application Only, Always On top. ***
    %s -n -O -p mx-tools
    
    # Start a Program Only(only one instance), Always On top, Special Name. ***
    %s -n -O -p asherstint -S \"Ashers Tint\" 
    
    # Toggle a Program, Always On top. ***
    %s -O -p mx-tools
    
    # Toggle a Program, Always On top, Special Name. ***
    %s -O -p asherstint -S \"Ashers Tint\"
    
    # Toggle a Program, Below Others
    %s -B -p asherstint
    
    # Toggle a program, start hidden:
    %s -H -p asherstint
    
    # Toggle a program, start full screen:
    %s -F -p asherstint
    
    # Toggle a program, with Sticky to all desktops
    %s -Y -p asherstint
    
    # You can also do combinations: On top, full screen
    %s -O -F -p asherstint
    
    # Other combinations: Start hidden and below other windows
    %s -H -B -p asherstint
    
    # Other combinations: Start above others, and sticky to all desktops
    %s -O -Y -p asherstint
    
    # Other combinations: Start below, and sticky to all desktops
    %s -B -Y -p asherstint
    
    # Kill the program if it's running
    %s -kp synergy
    
    # Toggle a program with post arguments:
    This will toggle the program, flatpak
    %s -p \"flatpak\" -a \"run --branch=stable --arch=x86_64 --command=Fusion --file-forwarding com.carpeludum.KegaFusion @@ '/media/asher/5.0 TB Seagate/games/AshersBest/NBA Jam.bin' @@ \"
    
    # Toggle a program with Special Name: this will toggle the program 'ashersmediacenter'
    %s -p \"/home/asher/ProgramDocuments/ashersmediacenter/ashersmediacenter\" -s \"ashersmediacenter\"
    
     # Start a Program Only: with, special name and post arguments; This will only start the program 
    %s -n -p \"/usr/bin/flatpak\" -a \"run --branch=stable --arch=x86_64 --command=pcsx2-qt net.pcsx2.PCSX2\"
    
    # To Start Up Debugging type
    # This is NOT recommended using these options in a program, 
    #   these options are here for Developers ONLY
    %s -d
    %s -dnp mx-tools
    %s -dp synergy
    
    *** If the program does not find -p option, then a list of 
    ***     currently running programs will be displayed to
    ***     the terminal screen. Use the -S option with 
    ***     the correct name corresponding to the 
    ***     program window name
    *** This may also accure but the program get it wrong you
    ***     can use the command wmctrl -l to get a list of 
    ***     program names to use with the -S options
    ***     please always use double quotes if the name has
    ***     space in it.
    \n" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME" "$PROGRAMS_NAME"
    
    Created_By
}
function Help(){
    [ "$DEBUG" -eq 1 ] && printf "function Help line: %i\n" "$LINENO"
    [ "$Abnorman_Exit" -eq 0 ] && $Program_Clear
    DisplayHeader
     printf "Description of the script functions are:
     
     Syntax: %s [-d|e|h|k|l|n|o|O|p[ProgramsName]|s[SpecialName]|v|Y]
     options:
     -a <Post Arguments> Arguments:           Post arguments for program being specified, must be used with option -p
     -B                  Below Other Windows  The program after activation will have the option Always Below Other Windows. Cannot be used with -O; -O has priority
     -d                  Debug:               Turn Debug ON! This will print extensive developers information.
     -e ***************  Examples:            Command line examples for this Program.
     -F                  Fullscreen:          Start the application in fullscreen mode.
     -k                  Kill:                Turn off the program if it is running.
     -h                  Help:                Print this Help page.
     -H                  Hidden:              Start the application in hidden mode.
     -l                  License:             Print the license notification.
     -n                  No Kill:             Do not kill the program only start it up, with no repeat.
     -o                  Original Authors:    Print a list of authors that created this program.
     -O                  Always On Top:       The program after activation will have the option Always On Top Activated. Cannot be used with -B; -O has priority
     -p <ProgramsName>   Program:             Specify the program you want to toggle
     -s <SpecialName>    Special Name:        What program to turn off, must be used with option -p
     -S <SpecialName>    Special Name:        What is the name of the program to always be on top if different than the -p option, must be uses with option -B|-F|-H|-O
     -v                  Version:             Print software version and exit.
     -Y                  Sticky               Start the application with sticky to all desktops
     
     EXTRA_NOTE: For more help check out: %s -e
     
     Advanced Techniques; the output code
     The [-e|l|h|o|v]
     will all return 0
     otherwise:
     The return codes are:
     0 = Program was turned on
     1 = Program was turned off
     2 = Abnormal Exit\n" "$PROGRAMS_NAME" "$PROGRAMS_NAME"
    Created_By
}
function License(){
    [ "$DEBUG" -eq 1 ] && printf "function License line: %i\n" "$LINENO"
	DisplayHeader
	printf "License agreement is:
https://www.gnu.org/licenses/old-licenses/gpl-2.0.en.html\n"
	Created_By
}
function Version(){
    [ "$DEBUG" -eq 1 ] && printf "function Version line: %i\n" "$LINENO"
    printf "%s\n%s\n%s\n" "$Company_Name_Proper" "$Programs_Name_Proper" "$VERSION"
}
function Original_Authors(){
    [ "$DEBUG" -eq 1 ] && printf "function Original_Authors line: %i\n" "$LINENO"
    printf "**************************************************************
    %s
    
    A list of authors:
    Asher Simcha from %s
    Kerry from antiX
    anticapitalista from antiX
    secipolla from antiX
    dolphin oracle from mx linux version 17
    fehlix
    \n" "$Programs_Name_Proper" "$Company_Name_Proper"
    Created_By
}
function Created_By(){
    [ "$DEBUG" -eq 1 ] && printf "function created_by line: %i\n" "$LINENO"
    printf "This file is currently being developed by:
Ashers Simcha %s
    
For more information about this program go to:
%s\n" "$Company_Name_Proper" "$Website_Location"
}
function main(){
    [ "$DEBUG" -eq 1 ] && printf "function main line: %i\n" "$LINENO"
    local RESULTS=0
    if [ "$Activate_Special_Name" -eq 1 ]; then
        [ "$DEBUG" -eq 1 ] && printf "Activate_Special_Name: 1 line: %i" "$LINENO"
        RESULTS=$($Program_Ps -aux | $Program_Grep "$Special_Name" | $Program_Grep -c -v grep) # this is a Variable that I have know for a long time.
        RESULTS2=$($Program_Pgrep -f -c -u "$USER" -x "$Special_Name") # this was the original Variable that determined if the program was ON(running) or OFF(NOT running).
    else
        [ "$DEBUG" -eq 1 ] && printf "Activate_Special_Name: 0 line: %i" "$LINENO"
        RESULTS=$($Program_Ps -aux | $Program_Grep $PROGRAM | $Program_Grep -c -v grep) # this is a Variable that I have know for a long time.
        RESULTS2=$($Program_Pgrep -f -c -u "$USER" -x "$PROGRAM") # this was the original Variable that determined if the program was ON(running) or OFF(NOT running).
    fi
    #Default=0 # The DEFAULT program is NOT being used.
    if [ "$Default" -eq 0 ]; then # the default program is NOT being used and $RESULTS needs to be adjusted for some reason the results always come out 2 and if the program is running the results are 3.
        [ "$DEBUG" -eq 1 ] && printf "RESULTS will now be modified: %i line: %i\n" "$RESULTS" "$LINENO"
        ((RESULTS-=2))
        [ "$DEBUG" -eq 1 ] && printf "RESULTS Adjusted: %i line: %i\n" "$RESULTS" "$LINENO"
    fi
    if [ "$DEBUG" -eq 1 ]; then
        if [ "$Activate_Special_Name" -eq 1 ]; then
            printf "The program to start is: %s line: %i\n" "$PROGRAM"  "$LINENO"
            printf "The program to toggle is: %s line: %i\n" "$Special_Name"  "$LINENO"
        else
            printf "The program to toggle is: %s line: %i\n" "$PROGRAM"  "$LINENO"
        fi 
        printf "RESULTS:  %i line: %i\n" "$RESULTS" "$LINENO"
        printf "RESULTS2: %i line: %i\n" "$RESULTS2" "$LINENO"
        printf "NUMBER2:  %i line: %i\n" "$NUMBER2" "$LINENO"
    fi
    RESULTS=$((RESULTS + RESULTS2)) # Adds the two results.
    if [ "$RESULTS" -eq 0 ]; then # if both results both returned 0 then run the program.
        if [ "$KILL" -eq 0 ]; then
            [ "$DEBUG" -eq 1 ] && printf "Starting the Program: %s\n" "$PROGRAM"
            if [ "$Default" -eq 1 ]; then # DEFAULT program needs more adjusting
                if $Program_Grep -q "conky -c" "$HOME/.conky/conky-startup.sh" 2>/dev/null; then
                    launch_conky
                    autostart_on
                else
                    if command -v conky-manager2 >/dev/null; then
                        conky-manager2 &
                    elif command -v conky-manager >/dev/null; then
                        conky-manager &
                    fi
                fi
#           elif [ $PROGRAM == "synergy" ]; then # this where you can write exceptions in just add another elif with a new statement.
#               [ "$DEBUG" -eq 1 ] && printf "sysnergy is an exception program where special start up can go instead.\r\nPlease note; that this is just an example.\n"; fi
#               $PROGRAM & >/dev/null
            else
                [ "$DEBUG" -eq 1 ] && printf "This is where most programs will be started from line: %i\n" "$LINENO"
                if [ "$Activate_Arguments" -eq 1 ]; then
                    [ "$DEBUG" -eq 1 ] && printf "Running the Program %s %s line: %i" "${PROGRAM}" "${Arguments}" "$LINENO"
                    $PROGRAM "$Arguments" 2>/dev/null &
                else
                    [ "$DEBUG" -eq 1 ] && printf "Running the Program %s line: %i" "${PROGRAM}" "$LINENO"
                    $PROGRAM 2>/dev/null &
                fi
                if [ "$ALWAYSONTOP" -eq 1 ] || [ "$START_BELOW_OTHERS" -eq 1 ] || [ "$START_FULLSCREEN" -eq 1 ] || [ "$START_HIDDEN" -eq 1 ]; then
                    if [ $Always_On_Top_Special_Name -eq 1 ]; then
                        [ "$DEBUG" -eq 1 ] && printf "activating Always_On_Top program special parameters: %s line: %i\n" "$Special_Name" "$LINENO"
                        ProgramOnTop="$Special_Name"
                    else
                        [ "$DEBUG" -eq 1 ] && printf "activating Always_On_Top program: %s\n" "$PROGRAM"
                        ProgramOnTop="$PROGRAM"
                    fi
                    $Program_Sleep 2 # Allows the program to start up, and be seen by wmctrl
                    WindowId=$(GetWindowID "$ProgramOnTop")
                    if [ -n "$WindowId" ]; then
                        [ "$DEBUG" -eq 1 ] && printf "Window is Found line: %i\n" "$LINENO"
                        # If the window is found, set it to be always on top 
                        [ "$DEBUG" -eq 1 ] && printf "WindowId: %s\n" "$WindowId"
                    else
                        [ "$DEBUG" -eq 1 ] && printf "Window is NOT found line: %s\n" "$LINENO"
                        printf "%s \n" "$PROGRAMS_NAME"
                        printf "Did not find the program %s\n" "$PROGRAMS_NAME" "$ProgramOnTop"
                        printf "you have special options here: with the -n 'ProgramName' -S \"This Special Name\"\n"
                        printf "\n"
                        printf "Here is a list of names of programs currently running if the name is there\n"
                        printf "the just use the -S option for any special names:\n"
                        printf "Here is the output of all names currently running\n"
                        printf "\n"
                        $Program_Wmctrl -l | $Program_Awk '{for (i=4; i<=NF; i++) printf "%s%s", $i, (i<NF ? OFS : ORS)}'
                        printf "\n"
                        exit 2;
                    fi
                fi
                if [ "$ALWAYSONTOP" -eq 1 ]; then # start Above others
                    Always_On_Top "$WindowId"
                elif [ "$START_BELOW_OTHERS" -eq 1 ]; then # start Bellow others
                    Always_Below_Other_Windows "$WindowId"
                fi
                if [ "$START_FULLSCREEN" -eq 1 ]; then # Start Fullscreen
                    Start_Fullscreen "$WindowId"
                fi
                if [ "$START_HIDDEN" -eq 1 ]; then # start Hidden
                    Start_Hidden "$WindowId"
                fi
                if [ "$START_STICKY" -eq 1 ]; then
                    Start_Hidden "$WindowId"
                fi
                exit 0;
            fi
        fi
        exit 0; # this will now give a proper exit code.
    else # else if both results were greater then 1 the stop the program.
        if [ "$NoKill" -eq 0 ]; then
            [ "$DEBUG" -eq 1 ] && printf "Stopping the Program: %s line: %i\n" "$PROGRAM" "$LINENO"
            if [ "$Activate_Special_Name" -eq 1 ]; then
                
#                 if [ "$Special_Name" == "yad" ] || [ "$Special_Name" == "/usr/bin/yad" ]; then
#                     if [ "$DEBUG" -eq 1 ]; then
#                         printf "Special Name kill is YAD: %s line: %i\n" "$Special_Name" "$LINENO"
#                         printf "PROGRAM %s line: %i\n" "$PROGRAM" "$LINENO"
#                         PROGRAM_BASE=$(basename "$PROGRAM")
#                         PROGRAM_BASE="${PROGRAM_BASE%.*}"
#                         printf "PROGRAM_BASE %s line: %i\n" "$PROGRAM_BASE" "$LINENO"
                        # try and go get the windowsID
#                         local windowsID
#                         local pid
#                         windowsID=$(GetWindowID "$PROGRAM_BASE")
#                         
#                         if [ -n "$windowsID" ]; then # Not NULL
#                             printf "Found windowsID: %s line: %i\n" "$windowsID" "$LINENO"
#                             pid=$(xdotool getwindowpid $windowsID)
#                             if [ -n "$pid" ]; then
#                                 printf "pid was: %s line: %i" "$pid" "$LINENO"
#                             else
#                                 printf "pid was null. line: %i\n" "$LINENO"
#                             fi
#                         else # NULL
#                             printf "output was NULL PROGRAM_BASE: %s line: %i\n" "$PROGRAM_BASE" "$LINENO"
#                         fi
#                         local WindowName
#                         WindowName=$(xdotool getwindowname "$PROGRAM_BASE")
#                         WindowName=$(xdotool getwindowname "$PROGRAM_BASE")
#                         if [ -n "$WindowName" ]; then
#                             printf "WindowName: %s line: %i\n" "$WindowName" "$LINENO"
#                         else
#                             printf "WindowName was NULL, PROGRAM_BASE: %s line: %i\n" "$PROGRAM_BASE" "$LINENO"
#                         fi
#                     fi
                    # OK well in order to do this I want to see is I can get the WindowId 
                    # then just kill the program from there maybe
                    #        will NOT be able to use killall and must use kill 
                    # 
#                     local theseresults
#                     local theseoutput
#                     theseresults=$(ps -aux | grep "$PROGRAM_BASE" |  grep -iq "title=$PROGRAM_BASE" | grep -v "grep" )
#                     if [ -n "$theseresults" ]; then
#                         printf "theseresults: %s line: %i\n" "$theseresults" "$LINENO"
#                     else
#                         printf "theseresults was NULL, PROGRAM_BASE: %s line: %i\n" "$PROGRAM_BASE" "$LINENO"
#                     fi
#                     $Program_Killall -9 -u "$USER" "$Special_Name" --quiet
#                 else
#                     [ "$DEBUG" -eq 1 ] && printf "Special Name kill: %s line: %i\n" "$Special_Name" "$LINENO"
                    # $Program_Killall -u "$USER" "$Special_Name" --quiet
#                     $Program_Killall -9 -u "$USER" "$Special_Name" --quiet
#                 fi
                $Program_Killall -9 -u "$USER" "$Special_Name" --quiet
            else
                [ "$DEBUG" -eq 1 ] && printf "Normal Name kill: %s line: %i\n" "$PROGRAM" "$LINENO"
                
                $Program_Killall -9 -u "$USER" $PROGRAM --quiet
            fi
        else
            [ "$DEBUG" -eq 1 ] && printf "Skipping kill its a no kill program. line: %i\n" "$LINENO"
            exit 0; # the program is always on so return turned ON returning 0 zero.
        fi
        if [ "$PROGRAM" == "synergy" ]; then
            [ "$DEBUG" -eq 1 ] && printf "extra killall for synergy: killall: %s line: %i\n" "$PROGRAMB" "$LINENO"
            #PROGRAMB=synergys
            PROGRAMB="synergys"
            $Program_Killall -u "$USER" $PROGRAMB --quiet 
        fi
        if [ "$Default" -eq 1 ]; then # Default program needs more adjusting
            [ "$DEBUG" -eq 1 ] && printf "autostart for conky is starting line: %i\n" "$LINENO"
            autostart_off
        fi      
        exit 1; # this will now give a proper exit code the program was turned off.
    fi
}
# END OF FUNCTIONS

# PROGRAM STARTS HERE
while getopts "a:BdeFhHklnoOp:s:S:vY" options; do #Get the command line options
    case "${options}" in
        d) # Turn Debug On # Put Debug first 
            Debugging;
            [ "$DEBUG" -eq 1 ] && printf "DEBUGGING has been turned ON. line: %i\n" "$LINENO"
            ;;
        a) # Post Arguments
            Arguments="${OPTARG}"
            Activate_Arguments=1
            ;;
        B) # Always Below Other Windows
            START_BELOW_OTHERS=1
            ;;
        e) # Display Examples
            Examples;
            exit 0;;
        F) # Start in Fullscreen mode.
            START_FULLSCREEN=1
            ;;
        h) # display Help
            Help;
            exit 0;;
        H) # Start Hidden
            START_HIDDEN=1
            ;;
        k) # Kill the program if running
            KILL=1
            ;;
        l) # License notification.
            License;
            exit 0;;            
        n) # Do not kill the program only start it up
            [ "$DEBUG" -eq 1 ] && printf "No Kill Active\n";
            NoKill=1
            ;;
        o) # Display Original Authors
            Original_Authors
            exit 0;;
        O) # Always On Top 
            [ "$DEBUG" -eq 1 ] && printf "ALWAYSONTOP ACTIVE\n";
            ALWAYSONTOP=1
            ;;
        p) # user a different program
            PROGRAM="${OPTARG}" # Set $PROGRAM to specified value.
            Default=0 # The DEFAULT program is NOT being used
            ;;
        s) # Special Name if -p and kill name is different
            Special_Name="${OPTARG}" # This will be the name to kill
            Activate_Special_Name=1
            ;;
        S) # Always On Top Special Name
            Special_Name="${OPTARG}" # This will be the name to be always on top
            Always_On_Top_Special_Name=1
            ;;
        v) #print version
            Version
            exit 0;;
        Y)  # Start Sticky
            START_STICKY=1
            ;;
        \?) # Invalid option
            printf "Error: Invalid option(s)\n";
            exit_abnormal
            ;; 
        :)                                    # If expected argument omitted:
            printf "Error: -%s requires an argument.\n" "${OPTARG}"
            exit_abnormal                       # Exit abnormally.
            ;;
        *)                                    # If unknown (any other) option:
            exit_abnormal                       # Exit abnormally.
            ;;
    esac
done
main
