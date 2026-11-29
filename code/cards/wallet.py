# -*- coding: utf-8 -*-
r"""wallet.py - your other club cards, and the card in the slot.  The slot is data\save\seat1_club.bin, the
card the card reader stand-in serves; your other cards wait in data\save\cards\, one file each.

Switching happens at a start, while nothing runs (the player chose "with a restart", 2026-10-06): the CLUB CARD panel
writes "card=FILE" (a file in cards\) or "card=new" into data\panel.txt and asks for RESTART NOW; play.py then
calls switch() before the card reader starts.

A switch is two renames inside data\save (each one step on the same disk): the card in the slot goes to cards\
under its club's name, then the chosen card goes into the slot.  play.py takes the request line out only after
both, so a switch stopped half way is finished at the next start.  No card is ever overwritten or deleted: a name
already taken gets " (2)", " (3)" ...  "new" leaves the slot empty: the card reader then serves a NEW card, and the
game makes a club when it goes in (as on the very first run).
"""
import os
import re

import kit_common as K

SLOT = os.path.join(K.SAVE, "seat1_club.bin")
WALLET = os.path.join(K.SAVE, "cards")
NEW = os.path.join(K.SAVE, "seat1_club.new.bin")      # the second card of a manager transfer (card_reader.py)


def club_label(card):
    """(the club's name as the panel draws it, or None; a short summary) of a card file - read-only"""
    from cards import view as V                               # here, not at the top: club_view lists the wallet too
    D = V.D
    state, bad = K.card_session(card)
    if state == "none":
        return None, "no file"
    if state == "unreadable":
        return None, "cannot be read"
    if state == "new":
        return None, "a new card - no club yet"
    try:
        header, blocks = D.read_card(card)
        _a, _b, chosen, _v = D.game_choice(header, blocks)
        d = D.decode(D.copy_of(blocks, chosen))
        lg = D.league(d)
        name = V.ascii_name(D.text(d[("Club", 0, "CLUB_NAME")])) or None
        if used_up(card):                                # its manager moved to a new card (finish_transfer)
            return name, "transferred to a new card"    # short: YOUR CARDS has ~27 letters beside its button
        return name, "Div %d %s, W%d D%d L%d%s" % (lg["division"], V.ordinal(lg["position_computed"]), lg["win"],
                                                    lg["draw"], lg["lose"], ", %d bad" % bad if bad else "")
    except Exception as ex:                              # a card the decoder cannot take: say so, never raise
        return None, "cannot be read (%s)" % ex.__class__.__name__


def safe(name):
    """a club name as a file name: no characters Windows refuses, no dots or spaces at the ends, 40 at most"""
    s = re.sub(r'[\\/:*?"<>|\x00-\x1f]', "_", name or "").strip(" .")[:40].strip(" .")
    return s or "club card"


def free_path(base, folder=None):
    """cards\\BASE.bin, or BASE (2).bin ... - a name nothing has yet"""
    folder = folder or WALLET
    p = os.path.join(folder, base + ".bin")
    n = 2
    while os.path.exists(p):
        p = os.path.join(folder, "%s (%d).bin" % (base, n))
        n += 1
    return p


def wallet(folder=None):
    """[(file name, club name or None, summary)] of the cards in cards\\, by file name"""
    folder = folder or WALLET
    try:
        files = sorted(f for f in os.listdir(folder) if f.lower().endswith(".bin") and
                       os.path.isfile(os.path.join(folder, f)))
    except OSError:
        return []
    return [(f,) + club_label(os.path.join(folder, f)) for f in files]


def move_board(card_from, card_to):
    """a card's own table (formation.py, 2026-10-08) goes with it: NAME.board beside NAME.bin.  Moved BEFORE its card, so
    a switch stopped half way finishes the same at the next start; a folder already under the new name (a leftover)
    is kept aside as " (2)" ..., never written over"""
    src, dst = os.path.splitext(card_from)[0] + ".board", os.path.splitext(card_to)[0] + ".board"
    if not os.path.isdir(src):
        return
    if os.path.exists(dst):
        n = 2
        while os.path.exists("%s (%d)" % (dst, n)):
            n += 1
        os.rename(dst, "%s (%d)" % (dst, n))
    os.rename(src, dst)


def counter(card):
    """a card file's use counter (header bytes 5-6: 0xFFFF blank, low byte 1 expired, 0 used up), or None"""
    try:
        with open(card, "rb") as f:
            raw = f.read(7)
    except OSError:
        return None
    return raw[5] | raw[6] << 8 if len(raw) == 7 else None


def used_up(card):
    """True for a card the game will not play again: counter low byte 0, its manager moved to a new card (Sega's
    transfer) - kept in your cards as a record, never put back in the slot"""
    c = counter(card)
    return c is not None and c != 0xFFFF and c & 0xFF == 0


def finish_transfer(slot=None, new=None, folder=None):
    """after Sega's manager transfer (2026-10-08: the card reader puts a blank card beside an expired one, the game
    moves the manager to it, makes a new club there and marks the old card used up - counter 0, its club still on
    it): the old card goes to your cards as "CLUB - transferred", its table with it, and the new card into the slot.
    At a start, while nothing runs (play.py, before the card reader).  -> (done, what to say); (False, "") when there
    is nothing to finish - no transfer, or one not done yet (the new card still blank).  Two renames, either order of
    a stop is finished at the next start; no card is ever overwritten."""
    slot, new, folder = slot or SLOT, new or NEW, folder or WALLET
    old_c, new_c = counter(slot), counter(new)
    if new_c is None or new_c == 0xFFFF:
        return False, ""
    if old_c is None and not os.path.exists(slot):       # stopped between the two renames: the second one now
        os.rename(new, slot)
        return True, "manager transfer finished: the new club is in the slot"
    if old_c is None or old_c & 0xFF != 0:
        return False, ""
    if K.card_session(new)[0] in ("unreadable", "none"):
        return False, "the new card from the transfer cannot be read - both cards stay where they are"
    os.makedirs(folder, exist_ok=True)
    name, _summary = club_label(slot)
    dst = free_path(safe(name or "club card")[:26] + " - transferred", folder)
    move_board(slot, dst)                                # the old club's table goes with it
    os.rename(slot, dst)
    os.rename(new, slot)                                 # the new club starts with no table of its own (formation.py)
    new_name, _summary = club_label(slot)
    return True, "manager transfer finished: %s went to your cards (%s, the game will not play it again); %s is in " \
                 "the slot" % (name or "the old club", os.path.basename(dst), new_name or "the new club")


def switch(request, slot=None, folder=None):
    """carry out "card=FILE" or "card=new" (nothing of the game may run: play.py calls it before the card reader
    starts) -> (done, what to say).  Never raises for a bad request: the slot is then left as it is."""
    slot, folder = slot or SLOT, folder or WALLET
    req = (request or "").strip()
    if req.lower() == "new":
        target = None
    else:
        if os.path.basename(req) != req or not req.lower().endswith(".bin"):
            return False, "\"%s\" is not one of your cards - the card in the slot stays" % req
        target = os.path.join(folder, req)
        if not os.path.isfile(target):
            return False, "%s is not in your cards (any more) - the card in the slot stays" % req
        if K.card_session(target)[0] in ("unreadable", "none"):
            return False, "%s cannot be read - it stays in your cards, the card in the slot stays" % req
        if used_up(target):
            return False, "%s is transferred - the game will not play it again; it stays in your cards, the card in " \
                          "the slot stays" % req
    os.makedirs(folder, exist_ok=True)
    put_away = ""
    if os.path.isfile(slot):                             # 1: the card in the slot goes to your cards, by club name
        name, _summary = club_label(slot)
        dst = free_path(safe(name or "club card"), folder)
        move_board(slot, dst)                            # its cards on the table go with it (formation.py)
        os.rename(slot, dst)                             # rename: never over an existing file
        put_away = "%s went to your cards (%s)" % (name or "the old card", os.path.basename(dst))
    if target is None:
        return True, (put_away + "; " if put_away else "") + "a NEW card is in the slot - put it in, and the game " \
                                                              "makes a club"
    move_board(target, slot)
    os.rename(target, slot)                              # 2: the chosen card into the slot
    name, _summary = club_label(slot)
    return True, (put_away + "; " if put_away else "") + "%s is in the slot" % (name or req)


def restore(request, slot=None, folder=None):
    """carry out "card_restore=FILE" (2026-11-29, the CLUB CARD panel's USE on a backup; until then the README said
    "close the game, then copy it over data\\save\\seat1_club.bin" and the panel "restoring one comes later") while
    nothing of the game runs -> (done, what to say).  FILE must be one of the slot card's own backups in backup\\.
    The card in the slot is backed up first, under the same naming as every save's backup, so the restore can be
    undone with another USE; the backup then goes in through a temporary file and one replace (a stop half way
    leaves the old card or the restored one, never a short file).  Never raises for a bad request: the slot stays."""
    import shutil
    import time
    slot = slot or SLOT
    folder = folder or os.path.join(os.path.dirname(slot), "backup")
    req, base = (request or "").strip(), os.path.basename(slot) + "."
    if os.path.basename(req) != req or not (req.startswith(base) and req.endswith(".bak")):
        return False, "\"%s\" is not one of this card's backups - the card in the slot stays" % req
    src = os.path.join(folder, req)
    if not os.path.isfile(src):
        return False, "the backup %s is not there (any more) - the card in the slot stays" % req
    if K.card_session(src)[0] in ("unreadable", "none"):
        return False, "the backup %s cannot be read - the card in the slot stays" % req
    name, _summary = club_label(src)
    if os.path.isfile(slot):
        keep = os.path.join(folder, "%s%s.bak" % (base, time.strftime("%Y%m%d-%H%M%S")))
        n = 2
        while os.path.exists(keep):                      # two in one second: never over a backup
            keep = os.path.join(folder, "%s%s-%d.bak" % (base, time.strftime("%Y%m%d-%H%M%S"), n))
            n += 1
        shutil.copyfile(slot, keep)
    tmp = slot + ".restore.tmp"
    shutil.copyfile(src, tmp)
    os.replace(tmp, slot)
    return True, "the backup %s (%s) is in the slot again%s" % (
        req[len(base):-4], name or "its club", "; the card it replaced is a backup too" if os.path.isfile(slot) else "")
