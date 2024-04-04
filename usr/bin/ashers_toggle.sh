#!/usr/bin/bash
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
# Version: 3.09
VERSION="3.09"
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

# DEBUG=1 # Yes turn DEBUG on
DEBUG=0 # NO turn DEBUG off. This can be changed in CLI options
PROGRAM=conky

Company_Name="ashersprograms.com"
Company_Name_Proper="Ashers Programs.com"
PROGRAMS_NAME="ashers_toggle.sh"
Programs_Name_Proper="Ashers Toggle.sh"
Website_Location="https://$Company_Name/?program=asherstoggle"

Program_Clear="/usr/bin/clear"
Program_Echo="/usr/bin/echo"
Program_Grep="/usr/bin/grep"
Program_Killall="/usr/bin/killall"
Program_Mktemp="/usr/bin/mktemp"
Program_Pgrep="/usr/bin/pgrep"
Program_Ps="/usr/bin/ps"
Program_Rm="/usr/bin/rm"
Program_Sh="/usr/bin/sh"
Program_Sed="/usr/bin/sed"

# Internal Variables do NOT change
Default=1 # The Default program is being used otherwise the option -p was chosen.
NoKill=0 # This option is if you do not want to Kill the program and Just start it up
KILL=0 # This option if the program is running kill the program.
Special_Name="" # This is the variable if -p is like /usr/bin/NAMEOFPROGRAM then SN would be like NAMEOFPROGRAM(Find this name to kill)
Activate_Special_Name=0 # this is 1 if the user actives the -s (special name)
Arguments="" # This is the variable where post arguments are stored
Activate_Arguments=0 # this is 1 if user actives the option -a (post arguments)
Abnorman_Exit=0
# START OF FUNCTIONS

function exit_abnormal(){  # Function: Exit with error.
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function exit_abnormal line: $LINENO"
    Abnorman_Exit=1
    Help
    exit 2
}

function launch_conky(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function launch_conky line: $LINENO"
    local Conky_Temp
#     Conky_Temp=$($Program_Mktemp --tmpdir=${XDG_RUNTIME_DIR:-/tmp} conky-startup.sh.XXXXXXXXXXXX)
    Conky_Temp=$($Program_Mktemp --tmpdir="${XDG_RUNTIME_DIR:-/tmp}" conky-startup.sh.XXXXXXXXXXXX)
    $Program_Sed -e 's/^[[:space:]]*sleep.*/sleep 1s/' "$HOME"/.conky/conky-startup.sh > "$Conky_Temp"
    $Program_Sh "$Conky_Temp"
    $Program_Rm "$Conky_Temp"
}

function autostart_off(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function autostart_off line: $LINENO"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $Program_Sed -i -r s/Hidden=.*/Hidden=true/ "$HOME"/.config/autostart/conky.desktop
    fi
}

function autostart_on(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function autostart_on line: $LINENO"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $Program_Sed -i -r s/Hidden=.*/Hidden=false/ "$HOME"/.config/autostart/conky.desktop
    fi
}

function Debugging(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function Debugging line: $LINENO"
    DEBUG=1
}

function DisplayStarLine(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function DisplayStarLine line: $LINENO"
    $Program_Echo "******************************************************"
}

function DisplayHeader(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function DisplayHeader line: $LINENO"
    DisplayStarLine
    $Program_Echo "*********** $Company_Name_Proper **********************"
    $Program_Echo "*********** $Programs_Name_Proper *************************"
    $Program_Echo "*********** Version: $VERSION ****************************"
    DisplayStarLine
}

function Examples(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function Examples line: $LINENO"
    $Program_Clear
    DisplayHeader
    $Program_Echo "Syntax: $PROGRAMS_NAME [-a[Post Arguments]|d|e|g|h|k|n|o|p[ProgramsName]|s[SpecialName]|v]"
    $Program_Echo 
    $Program_Echo "# Displays this Example Section"
    $Program_Echo "$PROGRAMS_NAME -e"
    $Program_Echo 
    $Program_Echo "# Display the Help file"
    $Program_Echo "$PROGRAMS_NAME -h"
    $Program_Echo 
    $Program_Echo "# Display the License"
    $Program_Echo "$PROGRAMS_NAME -l"
    $Program_Echo 
    $Program_Echo "# Display original authors list"
    $Program_Echo "$PROGRAMS_NAME -o"
    $Program_Echo 
    $Program_Echo "# Display the Version information"
    $Program_Echo "$PROGRAMS_NAME -v"
    $Program_Echo 
    $Program_Echo "# Toggle Conky on and off (default with no parameters)"
    $Program_Echo "$PROGRAMS_NAME"
    $Program_Echo 
    $Program_Echo "# Toggle a program Synergy"
    $Program_Echo "$PROGRAMS_NAME -p synergy"
    $Program_Echo ""
    $Program_Echo "# Start a Program Only, run only one instance of the program:"
    $Program_Echo "$PROGRAMS_NAME -np mx-tools "
    $Program_Echo 
    $Program_Echo "# Kill the program if it's running"
    $Program_Echo "$PROGRAMS_NAME -kp synergy"
    $Program_Echo ""
    $Program_Echo "# Toggle a program with post arguments:"
    $Program_Echo "This will toggle the program, flatpak"
    $Program_Echo "$PROGRAMS_NAME -p \"flatpak\" -a \"run --branch=stable --arch=x86_64 --command=Fusion --file-forwarding com.carpeludum.KegaFusion @@ '/media/asher/5.0 TB Seagate/games/AshersBest/NBA Jam.bin' @@ \""
    $Program_Echo ""
    $Program_Echo "# Toggle a program with Special Name: this will toggle the program 'ashersmediacenter'"
    $Program_Echo "$PROGRAMS_NAME -p \"/home/asher/ProgramDocuments/ashersmediacenter/ashersmediacenter\" -s \"ashersmediacenter\""
    $Program_Echo ""
    $Program_Echo " # Start a Program Only: with, special name and post arguments; This will only start the program "
    $Program_Echo "$PROGRAMS_NAME -np \"/usr/bin/flatpak\" -a \"run --branch=stable --arch=x86_64 --command=pcsx2-qt net.pcsx2.PCSX2\""
    $Program_Echo "# "
    $Program_Echo "# To Start Up Debugging type"
    $Program_Echo "# This is NOT recommended using these options in a program, "
    $Program_Echo "#   these options are here for Developers ONLY"
    $Program_Echo "$PROGRAMS_NAME -d"
    $Program_Echo "$PROGRAMS_NAME -dnp mx-tools"
    $Program_Echo "$PROGRAMS_NAME -dp synergy"
    Created_By
}

function Help(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function Help line: $LINENO"
    [ "$Abnorman_Exit" -eq 0 ] && $Program_Clear
    DisplayHeader
    $Program_Echo "Description of the script functions are:"
    $Program_Echo 
    $Program_Echo "Syntax: $PROGRAMS_NAME [-d|e|h|k|l|n|o|p[ProgramsName]|s[SpecialName]|v]"
    $Program_Echo "options:"
    $Program_Echo "-a <Post Arguments> Arguments:           Post arguments for program being specified, must be used with option -p"
    $Program_Echo "-d                  Debug:               Turn Debug ON! This will print extensive developers information."
    $Program_Echo "-e ***************  Examples:            Command line examples for this Program."
    $Program_Echo "-k                  Kill;                Turn off the program if it is running."
    $Program_Echo "-h                  Help:                Print this Help page."
    $Program_Echo "-l                  License:             Print the license notification."
    $Program_Echo "-n                  No Kill:             Do not kill the program only start it up, with no repeat."
    $Program_Echo "-o                  Original Authors:    Print a list of authors that created this program."
    $Program_Echo "-p <ProgramsName>   Program:             Specify the program you want to toggle"
    $Program_Echo "-s <SpecialName>    Special Name:        What program to turn of program to turn off, must be used with option -p"
    $Program_Echo "-v                  Version:             Print software version and exit."
    $Program_Echo ""
    $Program_Echo "EXTRA_NOTE: For more help check out: $PROGRAMS_NAME -e"
    $Program_Echo ""
    $Program_Echo "Advanced Techniques; the output code"
    $Program_Echo "The [-e|l|h|o|v]"
    $Program_Echo "will all return 0"
    $Program_Echo "otherwise:"
    $Program_Echo "The return codes are:"
    $Program_Echo "0 = Program was turned on"
    $Program_Echo "1 = Program was turned off"
    $Program_Echo "2 = Abnormal Exit"
    Created_By
}

function License(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function License line: $LINENO"
	DisplayHeader
	$Program_Echo 
	$Program_Echo "License agreement is:"
	$Program_Echo "https://www.gnu.org/licenses/old-licenses/gpl-2.0.en.html"
	$Program_Echo 
	Created_By
}

function Version(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function Version line: $LINENO"
    $Program_Echo "$Company_Name_Proper"
    $Program_Echo "$Programs_Name_Proper"
    $Program_Echo "$VERSION"
}

function Original_Authors(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function Original_Authors line: $LINENO"
    $Program_Echo "**************************************************************"
    $Program_Echo "$Programs_Name_Proper"
    $Program_Echo ""
    $Program_Echo "A list of authors:"
    $Program_Echo ""
    $Program_Echo "Asher Simcha from $Company_Name_Proper"
    $Program_Echo "Kerry from antiX"
    $Program_Echo "anticapitalista from antiX"
    $Program_Echo "secipolla from antiX"
    $Program_Echo "dolphin oracle from mx linux version 17"
    $Program_Echo "fehlix"
    $Program_Echo ""
    Created_by
}

function Created_By(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function created_by line: $LINENO"
    $Program_Echo "This file is currently being developed:"
    $Program_Echo "Ashers Simcha $Company_Name_Proper"
    $Program_Echo ""
    $Program_Echo "For more information about this program go to:"
    $Program_Echo "$Website_Location"
    $Program_Echo ""
}

function main(){
    [ "$DEBUG" -eq 1 ] && $Program_Echo "function main"
    
    # $Activate_Special_Name
    # $Special_Name
    local RESULTS=0
#     local RESUTLS2=0
    if [ "$Activate_Special_Name" -eq 1 ]; then
        RESULTS=$($Program_Ps -aux | $Program_Grep "$Special_Name" | $Program_Grep -c -v grep) # this is a Variable that I have know for a long time.
        RESULTS2=$($Program_Pgrep -c -u "$USER" -x "$Special_Name") # this was the original Variable that determined if the program was ON(running) or OFF(NOT running).
    else
        RESULTS=$($Program_Ps -aux | $Program_Grep $PROGRAM | $Program_Grep -c -v grep) # this is a Variable that I have know for a long time.
        RESULTS2=$($Program_Pgrep -c -u "$USER" -x "$PROGRAM") # this was the original Variable that determined if the program was ON(running) or OFF(NOT running).
    fi
    #Default=0 # The DEFAULT program is NOT being used.
    if [ "$Default" -eq 0 ]; then # the default program is NOT being used and $RESULTS needs to be adjusted for some reason the results always come out 2 and if the program is running the results are 3.
        [ "$DEBUG" -eq 1 ] && $Program_Echo "RESULTS will now be modified: $RESULTS"
#         let "RESULTS -= 2"; # Subtracting 2 if the default PROGRAM is NOT running.
        ((RESULTS-=2))
        [ "$DEBUG" -eq 1 ] && $Program_Echo "RESULTS Adjusted: $RESULTS"
    fi
    if [ "$DEBUG" -eq 1 ]; then
        
        if [ "$Activate_Special_Name" -eq 1 ]; then
            echo "The program to start is: $PROGRAM"
            echo "The program to toggle is: $Special_Name"
        else
            $Program_Echo "The program to toggle is: $PROGRAM"
        fi 
        $Program_Echo "RESULTS: $RESULTS"
        $Program_Echo "RESULTS2: $RESULTS2"
        $Program_Echo "NUMBER2:  $NUMBER2"
    fi
    RESULTS=$((RESULTS + RESULTS2)) # Adds the two results.
    if [ "$RESULTS" -eq 0 ]; then # if both results both returned 0 then run the program.
        if [ "$KILL" -eq 0 ]; then
            [ "$DEBUG" -eq 1 ] && $Program_Echo "Starting the Program: " $PROGRAM
            if [ "$Default" -eq 1 ]; then # DEFAULT program needs more adjusting
#                 if [ grep -q "conky -c" "$HOME"/.conky/conky-startup.sh 2>/dev/null ]; then # Correction by shellcheck
#                 if grep -q "conky -c" "$HOME/.conky/conky-startup.sh" 2>/dev/null; then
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
#               [ "$DEBUG" -eq 1 ] && $Program_Echo "sysnergy is an exception program where special start up can go instead.\r\nPlease that this is just an example."; fi
#               $PROGRAM & >/dev/null
            else
                [ "$DEBUG" -eq 1 ] && $Program_Echo "This is where most programs will be started from "
                if [ "$Activate_Arguments" -eq 1 ]; then
#                     $PROGRAM $Arguments & >/dev/null
                    $PROGRAM "$Arguments" 2>/dev/null &
                else
#                     $PROGRAM & >/dev/null
                    $PROGRAM 2>/dev/null &
                fi
            fi
        fi
        exit 0; # this will now give a proper exit code.
    else # else if both results were greater then 1 the stop the program.
        [ "$DEBUG" -eq 1 ] && $Program_Echo "Stopping the Program: " $PROGRAM 
        if [ "$NoKill" -eq 0 ]; then
            if [ "$Activate_Special_Name" -eq 1 ]; then
                $Program_Killall -u "$USER" "$Special_Name" --quiet
            else
                $Program_Killall -u "$USER" $PROGRAM --quiet
            fi
        fi
        if [ "$PROGRAM" == "synergy" ]; then
            [ "$DEBUG" -eq 1 ] && $Program_Echo "extra killall for synergy: killall: $PROGRAMB"
            #PROGRAMB=synergys
            PROGRAMB="synergys"
            $Program_Killall -u "$USER" $PROGRAMB --quiet 
        fi
        if [ "$Default" -eq 1 ]; then # Default program needs more adjusting
            [ "$DEBUG" -eq 1 ] && $Program_Echo "autostart for conky is starting"
            autostart_off
        fi      
        exit 1; # this will now give a proper exit code
    fi
}
# END OF FUNCTIONS

# PROGRAM STARTS HERE
while getopts "a:dehklnop:s:v" options; do #Get the command line options
    case "${options}" in
        d) # Turn Debug On # Put Debug first 
            Debugging;
            [ "$DEBUG" -eq 1 ] && $Program_Echo "DEBUGGING has been turned ON. line: $LINENO"
            ;;
        a) # Post Arguments
            Arguments="${OPTARG}"
            Activate_Arguments=1
            ;;
        e) # Display Examples
            Examples;
            exit 0;;
        h) # display Help
            Help;
            exit 0;;
        k) # Kill the program if running
            KILL=1
            ;;
        l) # License notification.
            License;
            exit 0;;            
        n) # Do not kill the program only start it up
            NoKill=1
            ;;
        o) # Display Original Authors
            Original_Authors
            exit 0;;
        p) # user a different program
            PROGRAM="${OPTARG}" # Set $PROGRAM to specified value.
            Default=0 # The DEFAULT program is NOT being used
            ;;
        s) # Special Name if -p and kill name is different
            Special_Name="${OPTARG}" # This will be the name to kill
            Activate_Special_Name=1
            ;;
        v) #print version
            Version
            exit 0;;
        \?) # Invalid option
            $Program_Echo "Error: Invalid option(s)";
            exit_abnormal
            ;; 
        :)                                    # If expected argument omitted:
            $Program_Echo "Error: -${OPTARG} requires an argument."
            exit_abnormal                       # Exit abnormally.
            ;;
        *)                                    # If unknown (any other) option:
            exit_abnormal                       # Exit abnormally.
            ;;
    esac
done
main
