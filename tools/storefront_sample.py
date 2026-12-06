#!/usr/bin/env python3
"""Collect public US Apple software catalog evidence, without account access.

Run on a machine already permitted to reach https://itunes.apple.com. Uses the
standard system proxy/TLS configuration; there is no proxy override or fallback.
This records listing claims, not hands-on app tests or customer reviews.
"""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import sys
import time
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode, urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener


BASE_URL = "https://itunes.apple.com"
DEFAULT_TERMS = ["Alphabet Lore", "Number Lore", "Numberblocks"]
MAX_RESPONSE_BYTES = 8 * 1024 * 1024


class AppleOnlyRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, response, code, message, headers, new_url):
        parsed = urlsplit(new_url)
        if parsed.scheme != "https" or parsed.hostname != "itunes.apple.com" or parsed.port not in (None, 443):
            raise ValueError("Catalog redirect to another origin refused; no alternate host requested")
        return super().redirect_request(request, response, code, message, headers, new_url)


def compact_text(value: object, maximum: int = 440) -> str:
    text = " ".join(str(value or "").split())
    return text if len(text) <= maximum else text[: maximum - 1].rstrip() + "…"


def string_list(value: object) -> list[str]:
    return [item for item in value if isinstance(item, str)] if isinstance(value, list) else []


def record_app(app: dict) -> dict:
    """Keep returned evidence separate from conclusions the endpoint cannot prove."""
    devices = string_list(app.get("supportedDevices"))
    ipad_devices = [device for device in devices if device.lower().startswith("ipad")]
    features = string_list(app.get("features"))
    universal = "iosUniversal" in features
    support = "declared" if ipad_devices or universal else ("not_declared_in_returned_fields" if devices else "unknown")
    description = str(app.get("description") or "")
    statements = [
        compact_text(sentence, 260)
        for sentence in re.split(r"(?<=[.!?])\s+|\n+", description)
        if re.search(r"\bin[ -]?app purchases?\b", sentence, flags=re.IGNORECASE)
    ][:3]
    count = app.get("userRatingCount")
    rating = app.get("averageUserRating")
    return {
        "id": app["trackId"],
        "title": app.get("trackName"),
        "developer": app.get("artistName"),
        "seller": app.get("sellerName"),
        "store_url": app.get("trackViewUrl"),
        "developer_url": app.get("artistViewUrl"),
        "genres": string_list(app.get("genres")),
        "price_label": app.get("formattedPrice"),
        "currency": app.get("currency"),
        "minimum_os_version": app.get("minimumOsVersion"),
        "content_advisory_rating": app.get("contentAdvisoryRating"),
        "version": app.get("version"),
        "initial_release_date": app.get("releaseDate"),
        "current_version_release_date": app.get("currentVersionReleaseDate"),
        "ipad_support": {
            "status": support,
            "features": features,
            "ipad_device_count": len(ipad_devices),
            "ipad_device_examples": ipad_devices[:4],
            "limitation": "Declared compatibility only; iPad behavior, layout quality and iPhone compatibility mode are untested.",
        },
        "description_excerpt": compact_text(description),
        "iap_evidence": {
            "description_statements": statements,
            "limitation": "Only explicit description wording is captured. Absence of a statement does not establish absence of IAP; price does not establish IAP availability.",
        },
        "catalog_rating": {
            "average": rating if isinstance(rating, (int, float)) else None,
            "count": count if isinstance(count, int) else None,
            "limitation": "Aggregate US catalog fields at retrieval time; no review text or app experience was inspected.",
        },
        "ipad_screenshot_urls": string_list(app.get("ipadScreenshotUrls"))[:4],
        "screenshot_urls": string_list(app.get("screenshotUrls"))[:4],
    }


def parse_response(raw: bytes) -> dict:
    if len(raw) > MAX_RESPONSE_BYTES:
        raise ValueError("Apple response exceeds the bounded catalog response size")
    value = json.loads(raw)
    if not isinstance(value, dict) or not isinstance(value.get("results"), list):
        raise ValueError("Expected an Apple catalog object with a results array")
    return value


def fetch(url: str, timeout: float) -> dict:
    request = Request(url, headers={"Accept": "application/json", "User-Agent": "LoreCoast-CatalogEvidence/1.0"})
    try:
        # build_opener retains standard environment proxies and TLS verification.
        with build_opener(AppleOnlyRedirect()).open(request, timeout=timeout) as response:
            # Official endpoints should not redirect to a third-party origin.
            if not response.geturl().startswith(BASE_URL + "/"):
                raise ValueError("Unexpected catalog redirect origin; no data retained")
            return parse_response(response.read(MAX_RESPONSE_BYTES + 1))
    except HTTPError as error:
        raise ValueError(f"Official Apple endpoint returned HTTP {error.code}; no automatic retry attempted") from error
    except URLError as error:
        # Do not print proxy configuration, environment variables, or credentials.
        reason = str(error.reason)
        if "403" in reason and ("tunnel" in reason.lower() or "connect" in reason.lower()):
            message = "Connection blocked with 403 before an Apple response; check this machine's permitted network destinations"
        elif "CERTIFICATE_VERIFY_FAILED" in reason:
            message = "TLS certificate verification failed; TLS verification remains enabled"
        else:
            message = "Could not connect to the official Apple endpoint using the machine's existing network/TLS configuration"
        raise ValueError(message) from error
    except TimeoutError as error:
        raise ValueError("Official Apple endpoint timed out; no automatic retry attempted") from error


def markdown(report: dict) -> str:
    lines = ["# US App Store catalog sample", "", f"Retrieved: {report['retrieved_at_utc']} (UTC)", "", report["evidence_scope"], ""]
    if report["mode"] == "fixture":
        lines += ["**OFFLINE TEST FIXTURE — not verified App Store evidence.**", ""]
    for app in report["apps"]:
        lines += [
            f"## {compact_text(app['title'], 120)} — {app['id']}", "",
            f"Developer: {app['developer'] or 'not returned'}; seller: {app['seller'] or 'not returned'}.",
            f"Official listing: {app['store_url'] or 'URL not returned'}",
            f"Matched by: {', '.join(app['matched_queries'])}",
            f"iPad support: {app['ipad_support']['status']}; {app['ipad_support']['ipad_device_count']} iPad entries; features: {', '.join(app['ipad_support']['features']) or 'none returned'}.",
            f"Genres: {', '.join(app['genres'])}; price: {app['price_label'] or 'not returned'}; minimum iOS: {app['minimum_os_version'] or 'not returned'}.",
            f"Version: {app['version'] or 'not returned'}; updated: {app['current_version_release_date'] or 'not returned'}.",
            "", "Listing description excerpt:", "", "> " + app["description_excerpt"], "",
        ]
        statements = app["iap_evidence"]["description_statements"]
        lines.append("Explicit IAP wording: " + (" | ".join(statements) if statements else "Not established by returned description; do not infer no IAP."))
        rating = app["catalog_rating"]
        lines += [f"US catalog rating: {rating['average']} from {rating['count']} ratings (not reviewed individually).", ""]
    if report["errors"]:
        lines += ["## Access errors", ""]
        lines.extend(f"- {item['query']}: {item['message']}" for item in report["errors"])
        lines.append("")
    lines += ["## Limits", "", "Search results are relevance-ranked and incomplete. Listing statements, screenshots and aggregate ratings do not verify actual gameplay, brand authorization, ad load, purchase flows, educational quality, or polish. No app was installed or played, and no customer reviews were collected.", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--term", action="append", help="Search term; repeat to override the three defaults")
    parser.add_argument("--ids", help="Optional comma-separated numeric Apple app IDs to look up as well")
    parser.add_argument("--lookup-only", action="store_true", help="Use only --ids; omit the default searches")
    parser.add_argument("--limit", type=int, default=8, help="Results per term, 1–25 (default: 8)")
    parser.add_argument("--timeout", type=float, default=20, help="Timeout per request in seconds")
    parser.add_argument("--format", choices=("json", "markdown"), default="json")
    parser.add_argument("--output", type=Path, help="Output file; default is stdout")
    parser.add_argument("--fixture", type=Path, action="append", help="Offline test only: read Apple-shaped JSON instead of making ANY network requests")
    args = parser.parse_args()
    if not 1 <= args.limit <= 25 or not 1 <= args.timeout <= 60:
        parser.error("--limit must be 1–25 and --timeout 1–60 seconds")
    if args.ids and not re.fullmatch(r"[1-9][0-9]*(,[1-9][0-9]*)*", args.ids):
        parser.error("--ids must be comma-separated positive numeric Apple app IDs")
    if args.fixture and args.ids:
        parser.error("--fixture cannot be combined with --ids")
    if args.lookup_only and (not args.ids or args.term or args.fixture):
        parser.error("--lookup-only requires --ids and cannot be combined with --term or --fixture")
    terms = args.term or DEFAULT_TERMS
    if len(terms) > 8 or any(not term.strip() or len(term) > 150 for term in terms):
        parser.error("Provide 1–8 nonempty search terms, up to 150 characters each")
    report = {
        "mode": "fixture" if args.fixture else "official_catalog",
        "retrieved_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "country": "us",
        "evidence_scope": "Public Apple software catalog declarations only; no customer reviews or hands-on testing.",
        "queries": [], "apps": [], "errors": [],
    }
    requests = []
    if args.fixture:
        requests = [(f"fixture:{path.name}", None, path) for path in args.fixture]
    else:
        for term in ([] if args.lookup_only else terms):
            url = BASE_URL + "/search?" + urlencode({"term": term, "entity": "software", "country": "us", "limit": args.limit})
            requests.append((term, url, None))
        if args.ids:
            url = BASE_URL + "/lookup?" + urlencode({"id": args.ids, "entity": "software", "country": "us"})
            requests.append(("lookup:" + args.ids, url, None))
    apps_by_id = {}
    for index, (label, url, fixture_path) in enumerate(requests):
        if index and not args.fixture:
            time.sleep(3.2)  # Keep ordinary requests below roughly 20/minute.
        try:
            response = parse_response(fixture_path.read_bytes()) if fixture_path else fetch(url, args.timeout)
            records = response["results"]
            report["queries"].append({"query": label, "url": url, "returned_records": len(records)})
            for app in records:
                if not isinstance(app, dict) or app.get("kind") not in (None, "software"):
                    continue
                app_id = app.get("trackId")
                if not isinstance(app_id, int) or isinstance(app_id, bool) or app_id <= 0:
                    continue
                if app_id not in apps_by_id:
                    apps_by_id[app_id] = record_app(app)
                    apps_by_id[app_id]["matched_queries"] = []
                apps_by_id[app_id]["matched_queries"].append(label)
        except (ValueError, OSError) as error:
            report["errors"].append({"query": label, "url": url, "message": str(error)})
            # A destination block or service error is not permission to retry elsewhere.
            break
    report["apps"] = list(apps_by_id.values())
    output = json.dumps(report, ensure_ascii=False, indent=2) + "\n" if args.format == "json" else markdown(report)
    try:
        if args.output:
            args.output.write_text(output, encoding="utf-8")
        else:
            sys.stdout.write(output)
    except OSError:
        print("Could not write catalog output to the requested destination", file=sys.stderr)
        return 2
    return 1 if report["errors"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
