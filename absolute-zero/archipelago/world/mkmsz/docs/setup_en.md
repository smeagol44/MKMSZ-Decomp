# Mortal Kombat Mythologies: Sub-Zero Setup Guide

## Required Software

- [Absolute Zero](https://github.com/smeagol44/MKMSZ-Decomp), the native PC version for Windows, Linux and Steam Deck.
  It has the Archipelago client built in. No emulator, connector or Python is needed to play.
- Your own copy of the game: a ROM image of **Mortal Kombat Mythologies: Sub-Zero for Nintendo 64, USA** (Rev. 0).
  Neither Archipelago nor Absolute Zero contain any part of it.
- To generate a multiworld: [Archipelago](https://github.com/ArchipelagoMW/Archipelago/releases) 0.6.7 or later and
  `mkmsz.apworld`, which comes with Absolute Zero.

## Create a Config (.yaml) File

Double-click `mkmsz.apworld` to install it, restart the Archipelago Launcher and choose **Options Creator**, or
**Generate Template Options** for a commented file to edit. Every option is explained there.

## Generate and Host

1. Put the `.yaml` files of all players into Archipelago's `Players` folder. Only the person who generates needs the
   apworld files of all games.
2. Choose **Generate** in the Launcher. The result is a `.zip` file in the `output` folder.
3. Upload it on [archipelago.gg](https://archipelago.gg/uploads), or choose **Host** in the Launcher to run it on your own
   computer. Generating has to happen on your computer, since the website only generates games that it has itself.

There is no patch file. The seed's rules come from the server when you connect.

## Join a Multiworld Game

1. Start Absolute Zero and choose **Play**, **Archipelago**, **New connection**.
2. Enter the address, for example `archipelago.gg:38281`, your slot name exactly as in the `.yaml` file, and the
   password if the room has one.
3. Choose **Connect**. The stage map opens.

Every multiworld and slot has a session of its own with its own save. **Continue** goes on with the newest one,
**Sessions** lists all. If the room has another port the next time, change the address of the session there.

You can play on without a connection. What you find is sent as soon as you are connected again.
