from datetime import datetime, timezone

def calculate_score(alerts, now=datetime.now(timezone.utc)):
    score = 0
    for alert in alerts:
        delta = now - alert.time
        delta = delta.total_seconds()/60
        score += alert.points * 0.5 ** (delta / 5)
    print(f"[ScoringEngine] Hanno prodotto punteggio: {score}")
    return score
