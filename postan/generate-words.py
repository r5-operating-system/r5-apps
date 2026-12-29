#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Writes words/<language>.words from the translations of Mastodon. Those files
# are Mastodon's and stay under its licence, AGPL-3.0-or-later; this script has
# none of their texts.
#
#   postan/generate-words.py <mastodon>/app/javascript/mastodon/locales
#
# <mastodon> is the source of the version in VERSION below. --check says
# whether the files are up to date, without writing.
#
# A line is: the name that Postan uses, a tab, the text. A value is %name% in
# the text. In a text with a plural, the number is {0, plural, ...}, as
# BStringFormat of Haiku wants it, or %counter%.

import argparse
import json
import re
import sys
from pathlib import Path

VERSION = "5.0.4"
HERE = Path(__file__).resolve().parent

KEYS = """
home tabs_bar.home
messages tabs_bar.messages
notifications tabs_bar.notifications
explore tabs_bar.explore
feeds tabs_bar.public_feeds
saved navigation_bar.saved_posts
liked navigation_bar.liked_posts
account tabs_bar.account
custom tabs_bar.custom_feeds
tags tabs_bar.followed_hashtags
newPost tabs_bar.publish
search search.search_or_paste
reply status.reply
boost status.reblog
unboost status.cancel_reblog_private
like status.like
unlike status.unlike
save status.save
unsave status.remove_from_saved
more status.more
quote status.quote
translate status.translate
quoteGone status.quote_error.not_available
sensitive status.sensitive_warning
edited status.edited
showOriginal status.show_original
copyLink status.copy
muteConversation status.mute_conversation
unmuteConversation status.unmute_conversation
editPost status.edit
redraft status.redraft
delete status.delete
boosted status.reblogged_by
postBy status.title
replyingTo status.replying_to
showPost content_warning.show_post
hidePost content_warning.hide_post
showMedia content_warning.media.show_short
alt alt_text_badge.label
newItems load_pending
markRead notifications.mark_all_as_read
toTop column_header.scroll_to_top
showBoosts home.column_settings.show_reblogs
showReplies home.column_settings.show_replies
all notifications.filter.all
mentions notifications.filter.mentions
isReply notification.label.reply
isMessage notification.label.message
isMention notification.label.mention
isQuote notification.label.quote
didLike notification.like
didLikeMany notification.like.name_and_others_with_link
didBoost notification.reblog
didBoostMany notification.reblog.name_and_others_with_link
didFollow notification.follow
didFollowMany notification.follow.name_and_others
wantsFollow notification.follow_request
didPost notification.status
didUpdate notification.update
pollEnded notification.poll
ownPollEnded notification.own_poll
compose compose.post.title.new
composeEdit compose.post.title.edit
publish compose.publish
saveEdit compose.save
visibility compose.visibility.title
public privacy.public.short
followersOnly compose.privacy.followers
hide compose.discoverable
hideHint compose.discoverable.hint
unlisted compose.privacy.unlisted
toMessage compose.post.to_message
private privacy.message.short
warning compose.sensitive.placeholder
media upload_button.label
blurMedia compose.sensitive.blur
missingAlt compose.hints.missing-alt
tooLong compose.hints.too-long
discardTitle compose.cancel_modal.title
discardBody compose.cancel_modal.body
keepDraft compose.cancel_modal.continue
deleteDraft compose.cancel_modal.delete
altTitle confirmations.missing_alt_text.confirm
altHint alt_text_modal.describe_for_people_with_visual_impairments
altHintSound alt_text_modal.describe_for_people_with_hearing_impairments
cancel alt_text_modal.cancel
done alt_text_modal.done
deleteTitle confirmations.delete.title
deleteBody confirmations.delete.message
redraftTitle confirmations.redraft.title
redraftBody confirmations.redraft.message
follow account.follow
followBack account.follow_back
unfollow account.unfollow
requestFollow account.follow_request
cancelRequest account.follow_request_cancel
followsYou account.follows_you
blocked account.badges.blocked
muted account.badges.muted
bot account.badges.bot
mute account.mute
unmute account.unmute
block account.block
unblock account.unblock
report status.report
posts account.statuses_counter
following account.following_counter
followers account.followers_counter
activity account.activity
mediaTab account.media
featured account.featured
trendingPosts explore.trending_statuses
trendingTags explore.trending_tags
people explore.suggested_follows
feedAll firehose.all
feedLocal firehose.local
feedRemote firehose.remote
whoToFollow follow_suggestions.who_to_follow
noHome empty_column.home
noMessages empty_column.messages
noNotifications empty_column.notifications
noExplore empty_column.explore_statuses
noPublic empty_column.public
noSaved empty_column.bookmarked_statuses
noLiked empty_column.liked_posts
noTag empty_column.hashtag
noFeed empty_column.custom_feed
noPosts empty_column.account_timeline
noFeatured empty_column.account_featured_unknown.other
noResults search_results.no_results
loading loading_indicator.label
networkError bundle_column_error.network.title
retry bundle_column_error.retry
now relative_time.just_now
minutes relative_time.minutes
hours relative_time.hours
days relative_time.days
pollClosed poll.closed
pollResults poll.reveal
pollPeople poll.total_people
pollVotes poll.total_votes
vote poll.vote
voted poll.voted
reportTitle report.category.title_status
reportHint report.category.subtitle
reportDislike report.reasons.dislike
reportSpam report.reasons.spam
reportLegal report.reasons.legal
reportOther report.reasons.other
reportComment report.placeholder
reportForward report.forward
reportSend report.submit
login sign_in_banner.sign_in
createAccount sign_in_banner.create_account
logout navigation_bar.sign_out
""".split()
NAMES = dict(zip(KEYS[::2], KEYS[1::2]))

HEADER = f"""# SPDX-FileCopyrightText: 2016-2026 Eugen Rochko and the contributors and translators of Mastodon
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# From Mastodon {VERSION}, https://github.com/mastodon/mastodon,
# app/javascript/mastodon/locales/%s.json, by postan/generate-words.py: only
# the texts that Postan shows, with the names of their values written another
# way. Not edited by hand.
"""

PLURAL = re.compile(r"\{\s*(\w+)\s*,\s*plural\s*,")
VALUE = re.compile(r"\{\s*(\w+)\s*(?:,\s*number\s*)?\}")


def convert(text, number=None):
	"""The text as Postan reads it, or None for a form that it does not know.
	number: how Mastodon calls the value that has a plural in English."""
	text = re.sub(r"</?\w+>", "", text).replace("\n", " ").strip()
	if not text or re.search(r"[\x00-\x1f%<>]", text):
		return None
	plurals = len(PLURAL.findall(text))
	if plurals > 1:
		return None
	text = VALUE.sub(lambda found: "%counter%" if found[1] == number
		else f"%{found[1]}%", PLURAL.sub("{0, plural,", text))
	depth = 0
	for char in text:
		depth += {"{": 1, "}": -1}.get(char, 0)
		if depth < 0:
			return None
	if depth != 0 or (plurals == 0 and "{" in text):
		return None
	# BStringFormat undoes this in a text with a plural
	return text if plurals else text.replace("''", "'")


def values(text):
	found = set(re.findall(r"%\w+%", text))
	# the program gives both to a text with a plural
	return found | ({"#", "%counter%"} if "{0, plural," in text else set())


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("locales", type=Path)
	parser.add_argument("--check", action="store_true")
	options = parser.parse_args()

	english = json.loads((options.locales / "en.json").read_text(encoding="utf-8"))
	source, numbers = {}, {}
	for name, key in NAMES.items():
		if key not in english:
			sys.exit(f"ERROR: Mastodon has no text {key}")
		plural = PLURAL.search(english[key])
		numbers[name] = plural[1] if plural else None
		source[name] = convert(english[key], numbers[name])
		if source[name] is None:
			sys.exit(f"ERROR: {key} has a form that Postan does not know")

	written, stale, full = {}, [], 0
	for path in sorted(options.locales.glob("*.json")):
		texts = json.loads(path.read_text(encoding="utf-8"))
		lines = []
		for name, key in NAMES.items():
			text = texts.get(key)
			text = convert(text, numbers[name]) if isinstance(text, str) else None
			if text is None:
				continue
			if not values(text) <= values(source[name]):
				print(f"{path.stem}: left out {key}, its values are others than in English")
				continue
			lines.append(f"{name}\t{text}\n")
		# without the names of the places a language is not worth offering
		if not any(line.startswith("home\t") for line in lines):
			continue
		full += len(lines) == len(NAMES)
		written[path.stem + ".words"] = HEADER % path.stem + "".join(lines)

	folder = HERE / "words"
	for name, text in written.items():
		path = folder / name
		data = text.encode("utf-8")
		if path.is_file() and path.read_bytes() == data:
			continue
		stale.append(name)
		if not options.check:
			folder.mkdir(exist_ok=True)
			path.write_bytes(data)
	for path in folder.glob("*.words"):
		if path.name not in written:
			stale.append(path.name)
			if not options.check:
				path.unlink()
	print(f"{len(written)} languages, {full} of them with all {len(NAMES)} texts")
	if options.check and stale:
		sys.exit(f"ERROR: not up to date: {' '.join(sorted(stale))}")


if __name__ == "__main__":
	main()
