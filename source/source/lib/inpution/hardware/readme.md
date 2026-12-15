# Inpution's hardware manager

> * [Overview](#overview)
> * [What it does](#what-it-does)
>   * [What it doesn't do](#what-it-doesnt-do)
> * [Key terms](#key-terms)
> * [Misc.](#misc)


## Overview

**Inpution** is a source-only C++ middleware library that abstracts and simplifies control binds in game development.

The hardware manager is a sub-library for Inpution, but it can be used standalone in your projects if you want. It is essentially an in-memory mirror of the current state of the player's hardware devices used for the game, all simplified into input sources and their current value, ranging from 0 to 1.


## What it does

* Given an input, it updates its own internal hardware state.
* Converts an input into simpler inputs, if needed.
  * e.g. Simplifies a mouse wheel scrolled quickly with a value of 5, into 5 separate mouse wheel scroll events with a value of 1.
* Allows retrieving the value state of any input source.
* Has logic to reset the state of everything, acting as if the player released everything.


### What it doesn't do

* It does not obtain hardware information. It's not a hardware driver, it doesn't recognize keyboard, mouse, or controller hardware input events, it doesn't recognize controller or controller button names. Your program is the one that must obtain this information and feed it to the library.


## Key terms

* **Input source type**:
  * A type of hardware from which an input may come.
  * e.g. Keyboard key, controller analog stick axis (positive value), mouse wheel scrolling down.
* **Input source**:
  * A specific button, key, analog stick, etc. on a specific device.
  * e.g. The left bumper button on the second controller.
* **Input**:
  * A specific movement made by a human being, on a specific source, on a specific hardware device.
  * e.g. Tilting the right analog stick upwards by 50%.


## Misc.

* Project license: MIT license.
* Project developer: Espyo.
