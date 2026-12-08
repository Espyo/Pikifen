# Inpution's translator

> * [Overview](#overview)
> * [What it does](#what-it-does)
>   * [What it doesn't do](#what-it-doesnt-do)
> * [Key terms](#key-terms)
> * [Misc.](#misc)


## Overview

**Inpution** is a source-only C++ middleware library that abstracts and simplifies control binds in game development.

The translator is a sub-library for Inpution, but it can be used standalone in your projects if you want. It essentially stores a list of the player's control binds for the game, and when given a hardware input, translates that to one or more actions, respecting the binds.


## What it does

* Stores a list of binds (i.e. a control scheme).
* Stores an optional list of modifiers (e.g. Ctrl, for when users must tap Ctrl+S in an editor to save).
* Returns a list of actions resulting from a given input.
  * This includes checking if the required modifier inputs are being met.
* The actions are identified with an action type ID. Inpution and/or your game are the ones that need to understand what an action type ID means.


## Misc.

* Project license: MIT license.
* Project developer: Espyo.
