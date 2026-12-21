import Init

/-!
Numerical discharge for the bound 36/5. Each unit of shadow degree
supplies 300 units. The graph-theoretic inputs are the hypotheses
'Admissible' and 'Allowed' below. In particular this file does not
claim a formal verification of the graph searches or the geometric
incompatibility of the equality profile.
-/
set_option autoImplicit false
namespace ShadowDischarge

/-- A low neighbor with t adjacent sevens has d - t high donors. -/
def rate (d t : Nat) : Nat :=
  if d = 5 then (if t = 0 then 132 else if t = 1 then 165 else 220)
  else (if t = 0 then 60 else if t = 1 then 72 else 90)

theorem low (d t : Nat) (hd : d = 5 ∨ d = 6) (ht : t ≤ 2) :
    300*d + (d-t)*rate d t = 2160 := by
  have hh : t = 0 ∨ t = 1 ∨ t = 2 := by omega
  rcases hd with rfl | rfl <;> rcases hh with rfl | rfl | rfl <;> decide

theorem seven (n : Nat) (hn : 4 ≤ n) :
    2160 ≤ 300*7 + 15*n ∧ (300*7 + 15*n = 2160 ↔ n = 4) := by
  omega

/-- d is the degree of the donor, k counts non-low neighbors,
h counts sevens. The two triples count neighbors of degree five
and six respectively split by their own number of sevens. -/
structure Profile where
  d : Nat
  k : Nat
  h : Nat
  f₀ : Nat
  f₁ : Nat
  f₂ : Nat
  s₀ : Nat
  s₁ : Nat
  s₂ : Nat

def Profile.f (p : Profile) : Nat := p.f₀ + p.f₁
def Profile.s (p : Profile) : Nat := p.s₀ + p.s₁ + p.s₂
def Profile.cost (p : Profile) : Nat :=
  132*p.f₀ + 165*p.f₁ + 220*p.f₂ + 60*p.s₀ + 72*p.s₁ + 90*p.s₂ + 15*p.h

theorem rates (p : Profile) :
    p.cost = rate 5 0 * p.f₀ + rate 5 1 * p.f₁ + rate 5 2 * p.f₂ +
      rate 6 0 * p.s₀ + rate 6 1 * p.s₁ + rate 6 2 * p.s₂ + 15*p.h := by
  rfl

/-- Structural inputs, separated from the arithmetic. In order:
the degree partition, the low-neighbor restrictions at eight,
tip counts, the private seven positions, and the small k patterns. -/
structure Admissible (p : Profile) : Prop where
  high : 8 ≤ p.d
  split : p.d = p.k + p.f + p.f₂ + p.s
  positions : 4 ≤ p.k ∧ p.h ≤ p.k
  eight : p.d = 8 → p.f + p.f₂ + p.s ≤ 1 ∧ p.f₂ = 0
  eightFives : p.d = 8 → 0 < p.f → p.h ≤ 4
  one : 0 < p.f + p.f₂ + p.s → p.h + 1 ≤ p.k
  two : 0 < p.f + p.s → p.h + 2 ≤ p.k
  three : 3 ≤ p.f → p.h + 3 ≤ p.k
  twoSevens : 0 < p.s₂ → 2 ≤ p.h
  six : p.k ≤ 6 → 0 < p.f₂ → p.f₂ = 1 ∧ p.f ≤ 1
  five : p.k ≤ 5 → p.f₂ = 0 ∧ p.f ≤ 3
  pattern : p.k = 5 → p.f = 3 → p.h = 0 ∧ 1 ≤ p.f₀
  overlap : p.k = 5 → p.f = 2 → 2 ≤ p.s → p.h ≤ 1
  four : p.k = 4 → p.f ≤ 1
  full : p.k = 4 → 2 ≤ p.s → p.h = 0

def Saturated (p : Profile) : Prop :=
  p.f₀ = 0 ∧ p.f₂ = 0 ∧ p.s = 0 ∧
  p.d = 9 ∧ p.f₁ = 3 ∧ p.h = 3 ∧ p.k = 6

private theorem estimate (p : Profile) :
    p.cost + 33*p.f₀ ≤ 165*p.f + 220*p.f₂ + 90*p.s + 15*p.h := by
  unfold Profile.cost Profile.f Profile.s
  omega

private theorem sharper {p : Profile} (a : Admissible p) (h : p.h ≤ 1) :
    p.cost + 33*p.f₀ ≤ 165*p.f + 220*p.f₂ + 72*p.s + 15*p.h := by
  have z : p.s₂ = 0 := by
    have := a.twoSevens
    omega
  unfold Profile.cost Profile.f Profile.s
  omega

private theorem eight {p : Profile} (a : Admissible p) (d : p.d = 8) :
    p.cost < 240 := by
  have split := a.split
  have pos := a.positions
  have local8 := a.eight d
  have bound := estimate p
  by_cases f : 0 < p.f
  · have := a.eightFives d f
    omega
  · omega

private theorem nine {p : Profile} (a : Admissible p) (d : p.d = 9) :
    p.cost ≤ 540 ∧ (p.cost = 540 → Saturated p) := by
  have split := a.split
  have pos := a.positions
  have bound := estimate p
  suffices strictOrTight : p.cost < 540 ∨ p.cost = 540 ∧ Saturated p by
    rcases strictOrTight with lt | ⟨eq, sat⟩
    · exact ⟨by omega, fun h => False.elim (by omega)⟩
    · exact ⟨by omega, fun _ => sat⟩
  by_cases large : 7 ≤ p.k
  · left
    by_cases active : 0 < p.f + p.f₂ + p.s
    · have := a.one active
      omega
    · omega
  by_cases k6 : p.k = 6
  · by_cases expensive : 0 < p.f₂
    · left
      have := a.six (by omega) expensive
      have := a.two (by omega)
      omega
    by_cases someSix : 0 < p.s
    · left
      omega
    have := a.three (by omega)
    have defs : p.f = p.f₀ + p.f₁ := rfl
    unfold Saturated
    omega
  left
  have nonexpensive := a.five (by omega)
  by_cases k5 : p.k = 5
  · by_cases three : p.f = 3
    · have := a.pattern k5 three
      have := sharper a (by omega)
      omega
    by_cases two : p.f = 2
    · have := a.overlap k5 two (by omega)
      have := sharper a (by omega)
      omega
    omega
  have k4 : p.k = 4 := by omega
  have := a.four k4
  have := a.full k4 (by omega)
  have := sharper a (by omega)
  omega

private theorem large {p : Profile} (a : Admissible p) (d : 10 ≤ p.d) :
    p.cost + 2160 < 300*p.d := by
  have split := a.split
  have pos := a.positions
  have bound := estimate p
  by_cases k7 : 7 ≤ p.k
  · omega
  by_cases k6 : p.k = 6
  · by_cases expensive : 0 < p.f₂
    · have := a.six (by omega) expensive
      omega
    omega
  have := a.five (by omega)
  by_cases k5 : p.k = 5
  · omega
  have := a.four (by omega)
  omega

theorem high {p : Profile} (a : Admissible p) :
    p.cost + 2160 ≤ 300*p.d ∧ (p.cost + 2160 = 300*p.d ↔ Saturated p) := by
  have split : p.d = 8 ∨ p.d = 9 ∨ 10 ≤ p.d := by
    have := a.high
    omega
  have bound : p.cost + 2160 ≤ 300*p.d ∧ (p.cost + 2160 = 300*p.d → Saturated p) := by
    rcases split with d | d | d
    · have h := eight a d
      exact ⟨by omega, fun eq => False.elim (by omega)⟩
    · have h := nine a d
      exact ⟨by omega, fun eq => h.2 (by omega)⟩
    · have := large a d
      exact ⟨by omega, fun eq => False.elim (by omega)⟩
  refine ⟨bound.1, bound.2, ?_⟩
  unfold Saturated Profile.cost Profile.s
  omega

/-- A list of these entries records the local counts, one per vertex. -/
inductive Entry where
  | low (d t : Nat)
  | seven (donors : Nat)
  | high (p : Profile)

def Entry.degree : Entry → Nat
  | .low d _ => d
  | .seven _ => 7
  | .high p => p.d

def Entry.incoming : Entry → Nat
  | .low d t => (d-t)*rate d t
  | .seven n => 15*n
  | .high _ => 0

def Entry.outgoing : Entry → Nat
  | .high p => p.cost
  | _ => 0

def Allowed : Entry → Prop
  | .low d t => (d = 5 ∨ d = 6) ∧ t ≤ 2
  | .seven n => 4 ≤ n
  | .high p => Admissible p

def Tight : Entry → Prop
  | .low _ _ => True
  | .seven n => n = 4
  | .high p => Saturated p

private theorem entryBound {z : Entry} (a : Allowed z) :
    z.outgoing + 2160 ≤ 300*z.degree + z.incoming ∧
    (z.outgoing + 2160 = 300*z.degree + z.incoming ↔ Tight z) := by
  cases z with
  | low d t =>
    change (d = 5 ∨ d = 6) ∧ t ≤ 2 at a
    have := low d t a.1 a.2
    change 0 + 2160 ≤ 300*d + (d-t)*rate d t ∧
      (0 + 2160 = 300*d + (d-t)*rate d t ↔ True)
    simp [this]
  | seven n =>
    change 4 ≤ n at a
    have := seven n a
    change 0 + 2160 ≤ 300*7 + 15*n ∧ (0 + 2160 = 300*7 + 15*n ↔ n = 4)
    omega
  | high p =>
    exact high (p := p) a

def total (f : Entry → Nat) : List Entry → Nat
  | [] => 0
  | x :: xs => f x + total f xs

private theorem combine (o d i O D I n : Nat)
    (row : o + 2160 ≤ 300*d + i) (tail : O + 2160*n ≤ 300*D + I) :
    (o+O) + 2160*(n+1) ≤ 300*(d+D) + (i+I) ∧
    ((o+O) + 2160*(n+1) = 300*(d+D) + (i+I) →
      o + 2160 = 300*d + i ∧ O + 2160*n = 300*D + I) := by
  omega

private theorem accumulate (L : List Entry) (a : ∀ z ∈ L, Allowed z) :
    total Entry.outgoing L + 2160*L.length ≤ 300*total Entry.degree L + total Entry.incoming L ∧
    (total Entry.outgoing L + 2160*L.length = 300*total Entry.degree L + total Entry.incoming L →
      ∀ z ∈ L, Tight z) := by
  induction L with
  | nil => simp [total]
  | cons z zs ih =>
    have single := entryBound (a z (by simp))
    have rest := ih (fun x hx => a x (by simp [hx]))
    have h := combine _ _ _ _ _ _ _ single.1 rest.1
    refine ⟨h.1, ?_⟩
    intro eq x hx
    have e := h.2 eq
    rcases List.mem_cons.mp hx with rfl | mem
    · exact single.2.mp e.1
    · exact rest.2 e.2 x mem

/-- Transfers balance because the same amount is counted once at each end.
That balance, local admissibility and the structural elimination of equality
are separate hypotheses, not a graph encoding. -/
theorem discharge (L : List Entry) (a : ∀ z ∈ L, Allowed z)
    (balance : total Entry.outgoing L = total Entry.incoming L) :
    36*L.length ≤ 5*total Entry.degree L ∧
    (36*L.length = 5*total Entry.degree L → ∀ z ∈ L, Tight z) := by
  have b := accumulate L a
  exact ⟨by omega, fun eq => b.2 (by omega)⟩

theorem strictDischarge (L : List Entry) (a : ∀ z ∈ L, Allowed z)
    (balance : total Entry.outgoing L = total Entry.incoming L)
    (geometry : ¬ ∀ z ∈ L, Tight z) :
    36*L.length < 5*total Entry.degree L := by
  have b := discharge L a balance
  exact Nat.lt_of_le_of_ne b.1 (fun eq => geometry (b.2 eq))

#print axioms low
#print axioms seven
#print axioms rates
#print axioms high
#print axioms discharge
#print axioms strictDischarge

end ShadowDischarge
