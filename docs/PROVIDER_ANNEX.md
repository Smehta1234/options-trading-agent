# Provider & Data Feasibility Annex (P01)

> Investigation only — **no subscriptions purchased, no infrastructure provisioned,
> no credentials shared** (per the P01 authorization). This annex feeds the P21
> provider decision gate. Label definitions: **Verified (retrieved 2026-12-27)** =
> evidence quoted directly from the authoritative source during this assessment;
> **Provisional** = expected true but not yet evidenced here; **Unverified** = no
> source checked. Costs are labelled estimates. Assessment date: **2026-12-27**;
> re-verify before any purchase decision.

## Claim status (summary)

| Claim | Status | Evidence / source |
|---|---|---|
| SEC EDGAR is the official US filings source with acceptance timestamps (genuine point-in-time) | **Verified (retrieved 2026-12-27)** | sec.gov/edgar states EDGAR is "the primary way for companies and individuals to submit filings to the SEC in accord with the federal securities laws" and "is available to accept filings from 6 a.m. to 10 p.m. ET weekdays (except federal holidays)" — re-verify API terms at P41 |
| US cash-account settled-funds rule (good-faith violations) + T+1 equity settlement | **Verified (retrieved 2026-12-27)** | finra.org: "you can incur … a 'good faith violation' if you purchase a security with cash from a transaction that hasn't settled yet"; "The current settlement time for most equity trades is T+1, or the next business day" — re-verify at S12 |
| RBI publishes a daily INR/USD reference rate | **Verified (retrieved 2026-12-27)** | rbi.org.in displays "INR / 1 USD : 92.8311 — As at 1.00pm of December 24, 2026", sourced from FBIL, with a public archives section — machine-readable feed + exact availability timestamp still to confirm before P11/P18 (K-11) |
| NSE publishes official free EOD "bhavcopy" files; BSE equivalents exist | **Provisional pending verification** | official publication pages exist (nseindia.com/all-reports) but were not retrievable in this assessment (connection blocked); verify manual download, format and reuse terms at P20/P41 |
| Exchange real-time feeds are licensed; redistribution requires authorization | **Provisional pending verification** | exchange data-policy pages not retrievable in this assessment; verify NSE/BSE data-vendor terms + broker data terms |
| US pattern-day-trading rule: <$25,000 minimum equity restricts day trades in margin accounts | **Provisional pending verification** | not confirmed on the FINRA pages fetched in this assessment (404 on the dedicated day-trading page); verify the FINRA day-trading margin-requirements page before S12 |
| SEBI retail algo framework (registration/tagging/static IP/rate limits) applies to automated broker-API trading | **Provisional pending verification** | framework known to exist; current parameters and registration process not evidenced here — verify SEBI circulars + broker documentation (K-12) |
| Groww API: market-data endpoints, algo-trading permission, rate limits | **Unverified** (K-12) | Official Groww API docs; owner verification before P68 |
| Alpaca: free paper trading; free real-time data limited to IEX (~2–3% of consolidated US volume); SIP access paid; India-resident onboarding | **Unverified** (pricing/onboarding especially) | alpaca.markets docs; owner verification before P69 |
| Paid US historical/real-time vendors (Polygon, Databento, IBKR subscriptions): coverage, PIT correctness, pricing | **Unverified** — cost ranges below are estimates | Vendor docs; P21 decision |
| India intraday historical data availability/price | **Unverified** — expected scarce/paid | Vendor enquiries at P21 |
| Paid news APIs (Finnhub/Marketaux/Benzinga class): coverage, licensing, PIT archives | **Unverified**; PIT archives rarely included (K-10) | Vendor docs; optional decision after P41 |
| India broker ToS on automated personal trading | **Unverified** | Groww (candidate) terms; pre-P68 |

## India — market data

- **Real-time:** only via licensed/authorized channels. Practical candidates:
  broker-provided API data (Groww candidate — personal-use terms unverified) or a
  licensed market-data vendor (cost prohibitive at retail scale — estimate only).
  No free legal real-time NSE/BSE feed is assumed.
- **Historical EOD:** official exchange publications (bhavcopy class) — expected free
  (provisional: download, format and reuse terms to be verified, see summary),
  sufficient for daily-horizon research once adjusted for corporate actions.
- **Historical intraday:** not assumed available free; expected paid and uneven
  quality (unverified). Research designs must not depend on India intraday history
  until the P21 decision.
- **Corporate actions:** official NSE/BSE announcement pages (free — provisional,
  programmatic-access terms to be verified); building our own adjustment series from
  official actions is feasible and avoids unverified vendor adjustment logic
  (P20/P28 do this).

## US — market data

- **Real-time:** broker APIs (Alpaca candidate). Free tiers are typically
  IEX-only — a partial (~2–3% of consolidated volume) view, adequate for paper-phase
  mechanics, **not** for liquidity research (labelled unverified until P69 checks).
  Paid SIP access exists (estimate: tens to ~$120/month class — verify).
- **Historical:** broker/vendor APIs with explicit adjustment flags (Alpaca,
  Polygon, Databento class). P28 stores **both adjusted and unadjusted** series with
  availability timestamps, so vendor adjustment behaviour is auditable rather than
  trusted.
- **Corporate actions:** commercial sources exist; PIT correctness varies — verify
  before trusting (P21).

## News & filings (point-in-time)

- **US:** SEC EDGAR — official, free, API-accessible, acceptance-timestamped:
  the strongest genuinely-PIT source in this project's reach (**verified — retrieved
  2026-12-27**, see summary). Earnings
  calendars: free tiers exist, coverage/latency unverified.
- **India:** NSE/BSE corporate announcements and exchange filings — official and
  timestamped, but programmatic-access terms are **unverified**; before any automated
  ingestion, terms must be checked (P41 gate). Fallback: curated/manual ingestion.
- **Paid news APIs:** optional enrichment only; rarely include PIT archives (K-10) —
  news-alpha backtests stay hypothesis-grade without PIT data regardless of vendor.
- All news content is untrusted input (injection-resistant pipeline, P42/P44).

## FX data

- **Accounting plane (pinned daily reference):** the RBI reference rate is the
  leading candidate — **confirmed publishing daily (retrieved 2026-12-27**: FBIL-
  sourced ~1 pm IST INR/USD rate with a public archives section); machine-readable
  availability and exact timestamp semantics must still be verified before P11/P18
  config (K-11). Alternative: broker-provided daily conversion reference (verify).
- **Risk plane:** freshest validated broker/market FX marks from the same sources,
  with staleness bounds and fail-closed behaviour (A-33).

## Provider candidates (decision inputs for P21; no commitments)

| Need | Candidate(s) | Cost posture (estimate, verify) |
|---|---|---|
| India broker API | Groww | unknown — API terms + SEBI algo status unverified (K-12) |
| US broker + paper | Alpaca (candidate), IBKR (alternative) | paper free (verify); live costs/eligibility unverified |
| US real-time/historical | Alpaca (IEX free / SIP paid), Polygon, Databento | $0 → ~$30–120+/mo class |
| India historical EOD | Official exchange publications | $0 |
| India real-time / intraday history | Broker data / licensed vendors | unknown — P21 decision |
| News/filings | SEC EDGAR (free), NSE/BSE announcements (terms check), optional paid APIs | $0 start; optional ~$20–100/mo class |
| FX reference | RBI reference rate (candidate), broker references | $0 (verify availability) |
| LLM | separate gate (P43) | usage-based; budget owner-set |

## Operating-cost envelope (estimates only — nothing purchased)

Near-$0 start is feasible for Phase 1: EDGAR + official EOD + broker/paper data +
curated announcements. Paid data/news scale only after the P21 decision and only on
demonstrated need: indicative combined data+news spend $0–220/month class; LLM spend
is a separate P43 budget; VPS unchanged (A-17: Oracle Always Free candidate,
DigitalOcean BLR1 fallback). Every figure above is an estimate to be re-verified
against vendor pages at decision time.
