# Membership Entity

Membership Entity keeps memberships separate from user accounts. A membership
is a record of its own, with its own fields, number, terms and history, and
the member's account follows it: roles are given while the membership is
active and taken away when it lapses.

## Features

- Memberships are fieldable separately from users, and can have several types
  (individual, family, corporate and so on), each with its own role.
- A number for every membership, never reused, labelled as you choose
  (Memberships > Settings; "Membership number" by default), plus optional
  membership number fields checked for duplicates.
- Terms: one year, five years, lifetime or any length you define, with grace
  periods, a fixed renewal date for a membership year, and a full history.
- Join and renew forms, or send members to your own pages (a shop product,
  say) instead.
- Adding a membership for someone new creates their account on the same form,
  with the details your registration form asks for, a username made from a
  pattern you set, and a warning when they may already have an account.
  Existing accounts can be found by name, e-mail address or postcode.
- Lapsed members who rejoin can keep their old membership and number.
- Nothing is deleted automatically: a retention period protects lapsed
  memberships, and deleting a user keeps their membership record.
- A "do not contact" flag that stops all mail to a member.
- Views integration for listings, mailing lists and exports, including the
  member's expiry date and a renewal-due marker.

## Submodules

Enable only what the site needs.

- **Membership Entity Type** — create and configure membership types.
- **Membership Entity Term** — term lengths, expiry and renewals.
- **Membership Entity Hierarchy** — sub-members: memberships that belong to
  another, such as the members of a household or of an affiliated
  association. The parent's secretary can manage their own sub-members, one
  payment can renew everyone, and a renewals tab lists who is due. A
  Sub-members tab lists and searches them. Needs Term.
- **Membership Entity Postal Members** — members with no e-mail address. Their
  account gets an undeliverable address and no mail is sent to it.
- **Membership Entity Renewal Reminders** — e-mails members a set number of
  days before and after their membership expires, with wording you edit, and
  an optional daily summary for the membership secretary. Needs Term.
- **Membership Entity Ubercart** — sell memberships as Ubercart products. A
  Membership product feature joins or renews the buyer when the order is
  paid, copies a new member's address from the order into their account, and
  warns where Ubercart Roles would assign a conflicting role. Needs Term and
  Ubercart.

## Requirements

- [Entity Plus](https://backdropcms.org/project/entity_plus)
- [Entity UI](https://backdropcms.org/project/entity_ui)
- [Ubercart](https://backdropcms.org/project/ubercart), for Membership Entity
  Ubercart only

## Installation

1. Install this module and its requirements using the
   [official Backdrop CMS instructions](https://docs.backdropcms.org/documentation/extend-with-modules).
2. Enable Membership Entity and the submodules you need.
3. Create the roles your members should hold. The module creates none: each
   membership type names the role given while a membership is active.
4. Configure memberships at `admin/memberships`.

Upgrading from 1.0.x: run update.php. It enables Hierarchy and Postal Members
on sites that already use sub-members or postal members, so nothing changes.

Upgrading to 1.3.0: run update.php, which adds the Sub-members view. To have
usernames made for new members, set a pattern at Memberships > Settings and
tick "Display on user registration form" on the user fields the membership
form should ask for.

## Expiry field in Views

Membership Entity Term adds an **Expiry** field to views of memberships. The
module ships no view that uses it: add it to your own, such as a mailing list
exported as CSV (with Views Data Export) for a magazine printer.

In the field's settings, **Show** chooses between:

- **The expiry date**: the furthest end date of the membership's terms, in the
  date format you choose. Lifetime memberships show a text you set
  ("Lifetime").
- **A marker when the membership is due for renewal**: a short text, "E" by
  default, for memberships due for renewal, and blank for the rest. Label the
  column as your printer expects (e.g. "isExpiring"): it tells them who gets
  a renewal form in the envelope.

For the marker, **Due for renewal: expiring within [60] days** sets the
window, counted from when the view is run: 60 on 26 November means expiring
by 25 January. Memberships still listed whose end date has passed are marked
too.

The number of days is stored in the view, so an administrator can change it
in the Views UI. A view whose displays have their own field lists (a page
and a CSV export, say) has a copy of the field on each: change both.

There is also an **Expiry** filter, to list only the memberships expiring in
the next number of days (60 by default; set your own in the filter), e.g. a
"renewals due" page. It uses the same date as the field (lifetime
memberships never match) and counts from when the view is run, the same
window as the field's marker. Tick "Include memberships whose
expiry has already passed" to keep those whose cover has run out. Expose it
to let the person viewing change the number: the box starts with yours, and
left empty it does not filter. On a view of users, add the filter through the
user's membership relationship.

## Issues

Bugs and feature requests should be reported in
[the Issue Queue](https://github.com/backdrop-contrib/membership_entity/issues).

Feature requests will generally be developed as the need arises. If you write
a feature and submit a pull request it will gladly be considered.

## Security

The code changed in each release since 1.x-1.0.3 has been reviewed for the
kinds of vulnerability reported in the Drupal security advisories of
7 October to 18 November 2026, most recently on 23 November 2026 for
1.x-1.3.0. Those advisories were for Drupal 10/11 and do not apply to Backdrop
directly; the module was checked for the same classes of mistake.

Please report security issues privately to security@backdropcms.org, not in
the issue queue.

## Current Maintainers

- [Steve Moorhouse (albanycomputers)](https://github.com/albanycomputers)

Seeking co-maintainers.

## Credits

- Ported to Backdrop CMS by [Jayelless](https://github.com/jayelless) (James
  Scott) in July 2021; maintained by albanycomputers since July 2026.
- Based on [Membership Entity](https://www.drupal.org/project/membership_entity),
  maintained for Drupal by [Caleb Thorne](https://www.drupal.org/u/draenen).
- Drupal module sponsored in part by Monarch Digital
  (www.monarchdigital.com), the North American Rock Garden Society
  (www.nargs.org) and the Porsche Club of America (www.pca.org).

## License

This project is GPL v2 software. See the LICENSE.txt file in this directory
for complete text.
