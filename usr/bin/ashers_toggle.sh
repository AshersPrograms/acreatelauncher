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
# Version: 3.07
VERSION="3.07"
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

COMPANY_NAME="ashersprograms.com"
COMPANY_NAME_PROPER="Ashers Programs.com"
PROGRAMS_NAME="ashers_toggle.sh"
PROGRAMS_NAME_PROPER="Ashers Toggle.sh"

PROGRAM_CLEAR="usr/bin/clear"
PROGRAM_ECHO="/usr/bin/echo"
PROGRAM_GREP="/usr/bin/grep"
PROGRAM_KILLALL="/usr/bin/killall"
PROGRAM_MKTEMP="/usr/bin/mktemp"
PROGRAM_PGREP="/usr/bin/pgrep"
PROGRAM_PS="/usr/bin/ps"
PROGRAM_RM="/usr/bin/rm"
PROGRAM_SH="/usr/bin/sh"
PROGRAM_SED="/usr/bin/sed"

# Internal Variables do NOT change
DEFAULT=1 # The Default program is being used otherwise the option -p was chosen.
NOKILL=0 # This option is if you do not want to Kill the program and Just start it up
KILL=0 # This option if the program is running kill the program.
SPECIAL_NAME="" # This is the variable if -p is like /usr/bin/NAMEOFPROGRAM then SN would be like NAMEOFPROGRAM(Find this name to kill)
ACTIVATE_SPECIAL_NAME=0 # this is 1 if the user actives the -s (special name)
ARGUMENTS="" # This is the variable where post arguments are stored
ACTIVATE_ARGUMENTS=0 # this is 1 if user actives the option -a (post arguments)
ABNORMAL_EXIT=0
# START OF FUNCTIONS
launch_conky(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function launch_conky"
    CONKY_TEMP=$($PROGRAM_MKTEMP --tmpdir=${XDG_RUNTIME_DIR:-/tmp} conky-startup.sh.XXXXXXXXXXXX)
    $PROGRAM_SED -e 's/^[[:space:]]*sleep.*/sleep 1s/' "$HOME"/.conky/conky-startup.sh > $CONKY_TEMP
    $PROGRAM_SH $CONKY_TEMP
    $PROGRAM_RM $CONKY_TEMP
}
autostart_off(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function autostart_off"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $PROGRAM_SED -i -r s/Hidden=.*/Hidden=true/ "$HOME"/.config/autostart/conky.desktop
    fi
}
autostart_on(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function autostart_on"
    if [ -e "$HOME"/.config/autostart/conky.desktop ]; then
        $PROGRAM_SED -i -r s/Hidden=.*/Hidden=false/ "$HOME"/.config/autostart/conky.desktop
    fi
}
Debugging(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function Debugging"
    DEBUG=1
}
main(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function main"
    RESULTS=$($PROGRAM_PS -aux | $PROGRAM_GREP $PROGRAM | $PROGRAM_GREP -c -v grep) # this is a Variable that I have know for a long time.
    RESULTS2=$($PROGRAM_PGREP -c -u "$USER" -x $PROGRAM) # this was the original Variable that determined if the program was ON(running) or OFF(NOT running).
    #DEFAULT=0 # The DEFAULT program is NOT being used.
    if [ "$DEFAULT" -eq 0 ]; then # the default program is NOT being used and $RESULTS needs to be adjusted for some reason the results always come out 2 and if the program is running the results are 3.
        [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "RESULTS will now be modified: " $RESULTS
        let "RESULTS -= 2"; # Subtracting 2 if the default PROGRAM is NOT running.
        [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "RESULTS Adjusted: " $RESULTS
    fi
    if [ "$DEBUG" -eq 1 ]; then
        $PROGRAM_ECHO "The program to toggle is: " $PROGRAM
        $PROGRAM_ECHO "RESULTS: " $RESULTS
        $PROGRAM_ECHO "RESULTS2: " $RESULTS2
        $PROGRAM_ECHO "NUMBER2: " $NUMBER2
    fi
    let "RESULTS += $RESULTS2"; # Adds the two results.
    if [ "$RESULTS" -eq 0 ]; then # if both results both returned 0 then run the program.
        if [ "$KILL" -eq 0 ]; then
            [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "Starting the Program: " $PROGRAM
            if [ "$DEFAULT" -eq 1 ]; then # DEFAULT program needs more adjusting
                if [ $PROGRAM_GREP -q "conky -c" "$HOME"/.conky/conky-startup.sh 2>/dev/null ]; then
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
#               [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "sysnergy is an exception program where special start up can go instead.\r\nPlease that this is just an example."; fi
#               $PROGRAM & >/dev/null
            else
                [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "This is where most programs will be started from "
                if [ "$ACTIVATE_ARGUMENTS" -eq 1 ]; then
                    $PROGRAM $ARGUMENTS & >/dev/null
                else
                    $PROGRAM & >/dev/null
                fi
                
            fi
        fi
        exit 0; # this will now give a proper exit code.
    else # else if both results were greater then 1 the stop the program.
        [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "Stopping the Program: " $PROGRAM 
        if [ "$NOKILL" -eq 0 ]; then
            if [ "$ACTIVATE_SPECIAL_NAME" -eq 1 ]; then
                $PROGRAM_KILLALL -u "$USER" $SPECIAL_NAME --quiet
            else
                $PROGRAM_KILLALL -u "$USER" $PROGRAM --quiet
            fi
        fi
        if [ $PROGRAM == "synergy" ]; then
            [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "extra killall for synergy: killall: " $PROGRAMB
            PROGRAMB=synergys
            $PROGRAM_KILLALL -u "$USER" $PROGRAMB --quiet 
        fi
        if [ "$DEFAULT" -eq 1 ]; then # Default program needs more adjusting
            [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "autostart for conky is starting"
            autostart_off
        fi      
        exit 1; # this will now give a proper exit code
    fi
}

Examples(){
    $PROGRAM_CLEAR
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function Examples"
    $PROGRAM_ECHO "******************************************************"
    $PROGRAM_ECHO "*********** $COMPANY_NAME_PROPER **********************"
    $PROGRAM_ECHO "*********** $PROGRAMS_NAME_PROPER *************************"
    $PROGRAM_ECHO "*********** Version: $VERSION ****************************"
    $PROGRAM_ECHO "******************************************************"
    $PROGRAM_ECHO "Syntax: $PROGRAMS_NAME [-a[Post Arguments]|d|e|g|h|k|n|p[ProgramsName]|s[SpecialName]|v]"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Displays this Example Section"
    $PROGRAM_ECHO "$PROGRAMS_NAME -e"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Display the Help file"
    $PROGRAM_ECHO "$PROGRAMS_NAME -h"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Display the License"
    $PROGRAM_ECHO "$PROGRAMS_NAME -g"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Display the Version information"
    $PROGRAM_ECHO "$PROGRAMS_NAME -v"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Toggle Conky on and off (default with no parameters)"
    $PROGRAM_ECHO "$PROGRAMS_NAME"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# Toggle another program like Synergy"
    $PROGRAM_ECHO "$PROGRAMS_NAME -p synergy"
    $PROGRAM_ECHO ""
    $PROGRAM_ECHO "# Kill the program is it's running"
    $PROGRAM_ECHO "$PROGRAMS_NAME -kp synergy"
    $PROGRAM_ECHO ""
    $PROGRAM_ECHO "# Post arguments"
    $PROGRAM_ECHO ""
    $PROGRAM_ECHO "$PROGRAMS_NAME -p \"flatpak\" -a \"run --branch=stable --arch=x86_64 --command=Fusion --file-forwarding com.carpeludum.KegaFusion @@ '/media/asher/5.0 TB Seagate/games/AshersBest/NBA Jam.bin' @@ \""
    $PROGRAM_ECHO ""
    $PROGRAM_ECHO "# Special Name"
    $PROGRAM_ECHO "$PROGRAMS_NAME -p \"/usr/bin/flatpak\" -s \"flatpak\" -a \"run --branch=stable --arch=x86_64 --command=Fusion --file-forwarding com.carpeludum.KegaFusion @@ '/media/asher/5.0 TB Seagate/games/AshersBest/NBA Jam.bin' @@ \""
    $PROGRAM_ECHO ""
    $PROGRAM_ECHO "# No Lets Start a Program Only"
    $PROGRAM_ECHO "# and only one instance of the program"
    $PROGRAM_ECHO "$PROGRAMS_NAME -np mx-tools "
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "# "
    $PROGRAM_ECHO "# To Start Up Debugging type"
    $PROGRAM_ECHO "# This is NOT recommended using these options in a program, "
    $PROGRAM_ECHO "#   these options are here for Developers ONLY"
    $PROGRAM_ECHO "$PROGRAMS_NAME -d"
    $PROGRAM_ECHO "$PROGRAMS_NAME -dnp mx-tools"
    $PROGRAM_ECHO "$PROGRAMS_NAME -dp synergy"
    $PROGRAM_ECHO 
}

Help(){
    if [ "$ABNORMAL_EXIT" -eq 0 ]; then
        $PROGRAM_CLEAR
    fi
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function Help"
    # Display Help
    $PROGRAM_ECHO "Description of the script functions are:"
    $PROGRAM_ECHO 
    $PROGRAM_ECHO "Syntax: $PROGRAMS_NAME [-d|e|g|h|k|n|p[ProgramsName]|s[SpecialName]|v]"
    $PROGRAM_ECHO "options:"
    $PROGRAM_ECHO "-a <Post Arguments> Arguments post ProgramsName"
    $PROGRAM_ECHO "-d                  Turn Debug ON"
    $PROGRAM_ECHO "-e ***              Example for this Program."
    $PROGRAM_ECHO "-g                  Print the GPL license notification."
    $PROGRAM_ECHO "-k                  Kill the program if is is running."
    $PROGRAM_ECHO "-h                  Print this Help."
    $PROGRAM_ECHO "-n                  Do not kill the program only start it up, with no repeat."
    $PROGRAM_ECHO "-p <ProgramsName>   Specify the program you want to toggle."
    $PROGRAM_ECHO "-s <SpecialName>    Special Name to kill"
    $PROGRAM_ECHO "-v                  Print software version and exit."
    $PROGRAM_ECHO
}
exit_abnormal(){  # Function: Exit with error.
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function exit_abnormal"
    ABNORMAL_EXIT=1
    Help
    exit 2
}
License(){
    [ "$DEBUG" -eq 1 ] && $PROGRAM_ECHO "function License"
	# Display License notification
	$PROGRAM_ECHO 
	$PROGRAM_ECHO "License agreement is:"
	$PROGRAM_ECHO "https://www.gnu.org/licenses/gpl-3.0.en.html"
	$PROGRAM_ECHO 
}
Version(){
    $PROGRAM_ECHO "$COMPANY_NAME_PROPER"
    $PROGRAM_ECHO "$PROGRAMS_NAME_PROPER"
    $PROGRAM_ECHO "$VERSION"
}
# END OF FUNCTIONS

# PROGRAM STARTS HERE
while getopts "a:dehklnp:s:v" options; do #Get the command line options
    case "${options}" in
        a) # Post Arguments
            ARGUMENTS="${OPTARG}"
            ACTIVATE_ARGUMENTS=1
            ;;
        d) # Turn Debug On
            Debugging;
            $PROGRAM_ECHO "DEBUG is ON"
            ;;
        e) # Display Examples
            Examples;
            exit 0
            ;;
        h) # display Help
            Help;
            exit 0
            ;;
        k) # Kill the program if running
            KILL=1
            ;;
        l) # License notification.
            License;
            exit 0
            ;;            
        n) # Do not kill the program only start it up
            NOKILL=1
            ;;
        p) # user a different program
            PROGRAM="${OPTARG}" # Set $PROGRAM to specified value.
            DEFAULT=0 # The DEFAULT program is NOT being used
            ;;
        s) # Special Name if -p and kill name is different
            SPECIAL_NAME="${OPTARG}" # This will be the name to kill
            ACTIVATE_SPECIAL_NAME=1
            ;;
        v) #print version
            Version
            exit 0
            ;;
        \?) # Invalid option
            $PROGRAM_ECHO "Error: Invalid option(s)";
            exit_abnormal
            ;; 
        :)                                    # If expected argument omitted:
            $PROGRAM_ECHO "Error: -${OPTARG} requires an argument."
            exit_abnormal                       # Exit abnormally.
            ;;
        *)                                    # If unknown (any other) option:
            exit_abnormal                       # Exit abnormally.
            ;;
    esac
done
main
