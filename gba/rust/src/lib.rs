#![no_std]

pub const MAX_SIZE: usize = 20;
pub const EASY: u8 = 0;
pub const MEDIUM: u8 = 1;
pub const HARD: u8 = 2;

fn valid(size: usize) -> bool { (1..=MAX_SIZE).contains(&size) }

pub fn compute_clues(bits: u32, size: usize, out: &mut [u8]) -> usize {
    if !valid(size) || out.len() < size { return 0; }
    let mut count = 0;
    let mut run = 0;
    for i in 0..size {
        if bits & (1 << (size - 1 - i)) != 0 { run += 1; }
        else if run != 0 { out[count] = run; count += 1; run = 0; }
    }
    if run != 0 { out[count] = run; count += 1; }
    if count == 0 { out[0] = 0; 1 } else { count }
}

pub fn line_matches(bits: u32, size: usize, clues: &[u8]) -> bool {
    if !valid(size) || clues.is_empty() || clues.len() > size { return false; }
    let mut actual = [0; MAX_SIZE];
    let count = compute_clues(bits, size, &mut actual);
    count == clues.len() && &actual[..count] == clues
}

fn clear(line: &[i8], start: usize, len: usize) -> bool {
    line[start..start + len].iter().all(|&v| v != -1)
}

pub fn solve_line(line: &[i8], clues: &[u8], next: &mut [i8], changed: &mut bool) -> bool {
    let size = line.len();
    if !valid(size) || next.len() < size || clues.is_empty() || clues.len() > size { return false; }
    let count = if clues.len() == 1 && clues[0] == 0 { 0 } else { clues.len() };
    if clues[..count].iter().any(|&v| v == 0 || v as usize > size) { return false; }
    next[..size].copy_from_slice(line);
    *changed = false;
    if count == 0 {
        for i in 0..size {
            if line[i] == 1 { return false; }
            if line[i] == 0 { next[i] = -1; *changed = true; }
        }
        return true;
    }

    let mut f = [[false; MAX_SIZE + 1]; MAX_SIZE + 1];
    let mut b = [[false; MAX_SIZE + 1]; MAX_SIZE + 1];
    let mut fill = [false; MAX_SIZE];
    let mut empty = [false; MAX_SIZE];
    f[0][0] = true;
    for i in 0..size {
        for j in 0..=count {
            if !f[i][j] { continue; }
            if line[i] != 1 { f[i + 1][j] = true; }
            if j < count {
                let end = i + clues[j] as usize;
                if end > size || !clear(line, i, clues[j] as usize) { continue; }
                if j + 1 < count {
                    if end < size && line[end] != 1 { f[end + 1][j + 1] = true; }
                } else { f[end][count] = true; }
            }
        }
    }
    if !f[size][count] { return false; }
    b[size][count] = true;
    for i in (0..size).rev() {
        for j in (0..=count).rev() {
            if line[i] != 1 && b[i + 1][j] { b[i][j] = true; }
            if j < count {
                let len = clues[j] as usize;
                let end = i + len;
                if end > size || !clear(line, i, len) { continue; }
                if j + 1 < count {
                    if end < size && line[end] != 1 && b[end + 1][j + 1] { b[i][j] = true; }
                } else if b[end][count] { b[i][j] = true; }
            }
        }
    }
    for i in 0..size {
        if line[i] != 1 {
            for j in 0..=count {
                if f[i][j] && b[i + 1][j] { empty[i] = true; break; }
            }
        }
    }
    for start in 0..size {
        for j in 0..count.saturating_sub(1) {
            let end = start + clues[j] as usize;
            if f[start][j] && end < size && line[end] != 1
                && clear(line, start, clues[j] as usize) && b[end + 1][j + 1] {
                empty[end] = true;
            }
        }
    }
    for start in 0..size {
        for j in 0..count {
            let end = start + clues[j] as usize;
            if !f[start][j] || end > size || !clear(line, start, clues[j] as usize) { continue; }
            if j + 1 < count {
                if end >= size || line[end] == 1 || !b[end + 1][j + 1] { continue; }
            } else if !b[end][count] { continue; }
            fill[start..end].fill(true);
        }
    }
    for i in 0..size {
        if line[i] != 0 { continue; }
        if !fill[i] && !empty[i] { return false; }
        if fill[i] && !empty[i] { next[i] = 1; *changed = true; }
        else if empty[i] && !fill[i] { next[i] = -1; *changed = true; }
    }
    true
}

pub fn extract_clues(rows: &[u32], size: usize,
    row_counts: &mut [u8], row_clues: &mut [[u8; MAX_SIZE]],
    col_counts: &mut [u8], col_clues: &mut [[u8; MAX_SIZE]]) -> bool {
    if !valid(size) || rows.len() < size || row_counts.len() < size || row_clues.len() < size
        || col_counts.len() < size || col_clues.len() < size { return false; }
    let mut cols = [0u32; MAX_SIZE];
    for r in 0..size {
        row_counts[r] = compute_clues(rows[r], size, &mut row_clues[r]) as u8;
        for c in 0..size {
            if rows[r] & (1 << (size - 1 - c)) != 0 { cols[c] |= 1 << (size - 1 - r); }
        }
    }
    for c in 0..size { col_counts[c] = compute_clues(cols[c], size, &mut col_clues[c]) as u8; }
    true
}

pub fn solve_grid(size: usize, rc: &[u8], rcl: &[[u8; MAX_SIZE]], cc: &[u8],
    ccl: &[[u8; MAX_SIZE]], grid: &mut [[i8; MAX_SIZE]],
    passes: &mut u8, first_percent: &mut u8, solved: &mut bool) -> bool {
    if !valid(size) || rc.len() < size || rcl.len() < size || cc.len() < size
        || ccl.len() < size || grid.len() < size { return false; }
    for row in grid.iter_mut().take(size) { row[..size].fill(0); }
    *passes = 0; *first_percent = 0; *solved = false;
    let mut progress = true;
    while progress && (*passes as usize) < size * 4 {
        progress = false;
        *passes += 1;
        for r in 0..size {
            if rc[r] as usize > size { return false; }
            let mut next = [0i8; MAX_SIZE]; let mut changed = false;
            if !solve_line(&grid[r][..size], &rcl[r][..rc[r] as usize], &mut next, &mut changed) { return false; }
            if changed { grid[r][..size].copy_from_slice(&next[..size]); progress = true; }
        }
        for c in 0..size {
            if cc[c] as usize > size { return false; }
            let mut line = [0i8; MAX_SIZE]; let mut next = [0i8; MAX_SIZE]; let mut changed = false;
            for r in 0..size { line[r] = grid[r][c]; }
            if !solve_line(&line[..size], &ccl[c][..cc[c] as usize], &mut next, &mut changed) { return false; }
            if changed { for r in 0..size { grid[r][c] = next[r]; } progress = true; }
        }
        if *passes == 1 {
            let n = grid[..size].iter().flat_map(|r| r[..size].iter()).filter(|&&v| v != 0).count();
            *first_percent = (n * 100 / (size * size)) as u8;
        }
    }
    *solved = grid[..size].iter().all(|r| r[..size].iter().all(|&v| v != 0));
    true
}

fn random(state: &mut u32) -> u32 {
    *state = state.wrapping_mul(1_664_525).wrapping_add(1_013_904_223);
    *state
}
fn below(state: &mut u32, limit: u32) -> u32 { (random(state) >> 8) % limit }

fn candidate(size: usize, difficulty: u8, state: &mut u32, rows: &mut [u32; MAX_SIZE]) {
    for r in 0..size {
        let mut bits = 0u32;
        if difficulty <= MEDIUM {
            let chance = if difficulty == EASY { 47 } else { 40 };
            let max_run = (if difficulty == EASY { size * 55 / 100 } else { size * 35 / 100 }).max(2);
            let mut c = 0;
            while c < size {
                if below(state, 100) < chance {
                    let mut run = below(state, max_run as u32) as usize + 1;
                    if difficulty == EASY { run = run.max(2); }
                    run = run.min(size - c);
                    for i in 0..run { bits |= 1 << (size - 1 - c - i); }
                    c += run + 1;
                } else { c += 1; }
            }
        } else {
            for c in 0..size {
                let mut chance = 37;
                if c > 0 && bits & (1 << (size - c)) != 0 { chance += 12; }
                if r > 0 && rows[r - 1] & (1 << (size - 1 - c)) != 0 { chance += 12; }
                if below(state, 100) < chance { bits |= 1 << (size - 1 - c); }
            }
        }
        rows[r] = bits;
    }
}

pub fn generate_puzzle(size: usize, seed: u32, difficulty: u8, rows: &mut [u32; MAX_SIZE]) -> bool {
    if !valid(size) || difficulty > HARD { return false; }
    let mut state = if seed == 0 { 1 } else { seed };
    let mask = (1u32 << size) - 1;
    let mut best = [0u32; MAX_SIZE]; let mut best_score = i32::MIN; let mut found = false;
    for _ in 0..if size == 20 { 110 } else { 85 } {
        candidate(size, difficulty, &mut state, rows);
        let mut filled = 0;
        for r in 0..size { rows[r] &= mask; filled += rows[r].count_ones() as usize; }
        let total = size * size;
        if filled * 100 < total * 24 || filled * 100 > total * 84 { continue; }
        let mut rc = [0u8; MAX_SIZE]; let mut cc = [0u8; MAX_SIZE];
        let mut rcl = [[0u8; MAX_SIZE]; MAX_SIZE]; let mut ccl = [[0u8; MAX_SIZE]; MAX_SIZE];
        let mut grid = [[0i8; MAX_SIZE]; MAX_SIZE];
        let mut passes = 0; let mut percent = 0; let mut solved = false;
        if !extract_clues(rows, size, &mut rc, &mut rcl, &mut cc, &mut ccl)
            || !solve_grid(size, &rc, &rcl, &cc, &ccl, &mut grid, &mut passes, &mut percent, &mut solved)
            || !solved { continue; }
        let (score, exact) = match difficulty {
            EASY => (percent as i32 * 10 - passes as i32 * 60, passes <= 3 && percent >= 48),
            MEDIUM => {
                let delta = (percent as i32 - 35).abs();
                (1000 - delta * 14 + passes.min(6) as i32 * 40,
                 passes >= 2 && (16..=56).contains(&percent))
            }
            _ => ((100 - percent as i32) * 10 + passes.min(12) as i32 * 90,
                 passes >= (if size == 5 { 2 } else { 4 }) && percent <= 32),
        };
        if !found || score > best_score { best[..size].copy_from_slice(&rows[..size]); best_score = score; found = true; }
        if exact { return true; }
    }
    if found { rows[..size].copy_from_slice(&best[..size]); }
    else { for r in 0..size { rows[r] = if r % 2 == 0 { mask } else { 0 }; } }
    true
}

#[cfg(test)]
extern crate std;

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn clues_and_line_solver() {
        let mut clues = [0; MAX_SIZE];
        let n = compute_clues(0x319, 10, &mut clues);
        assert_eq!(&clues[..n], &[2, 2, 1]);
        assert!(line_matches(0x319, 10, &[2, 2, 1]));
        let mut next = [0; MAX_SIZE]; let mut changed = false;
        assert!(solve_line(&[0, 0, 0, 0, 0], &[3], &mut next, &mut changed));
        assert!(changed);
        assert_eq!(&next[..5], &[0, 0, 1, 0, 0]);
    }

    #[test]
    fn generated_puzzles_are_repeatable_and_solvable() {
        for size in [5, 10, 15, 20] {
            for difficulty in [EASY, MEDIUM, HARD] {
                let mut a = [0; MAX_SIZE]; let mut b = [0; MAX_SIZE];
                assert!(generate_puzzle(size, 1234 + size as u32, difficulty, &mut a));
                assert!(generate_puzzle(size, 1234 + size as u32, difficulty, &mut b));
                assert_eq!(&a[..size], &b[..size]);
                let mut rc = [0; MAX_SIZE]; let mut cc = [0; MAX_SIZE];
                let mut rcl = [[0; MAX_SIZE]; MAX_SIZE]; let mut ccl = [[0; MAX_SIZE]; MAX_SIZE];
                let mut grid = [[0; MAX_SIZE]; MAX_SIZE];
                let mut passes = 0; let mut percent = 0; let mut solved = false;
                assert!(extract_clues(&a, size, &mut rc, &mut rcl, &mut cc, &mut ccl));
                assert!(solve_grid(size, &rc, &rcl, &cc, &ccl, &mut grid,
                                   &mut passes, &mut percent, &mut solved));
                assert!(solved);
            }
        }
    }
}


#[no_mangle]
pub unsafe extern "C" fn picross_rs_line_matches(
    bits: u32, size: u8, clues: *const u8, clue_count: u8,
) -> bool {
    if clues.is_null() || clue_count == 0 || clue_count as usize > MAX_SIZE {
        return false;
    }
    let clues = core::slice::from_raw_parts(clues, clue_count as usize);
    line_matches(bits, size as usize, clues)
}

#[no_mangle]
pub unsafe extern "C" fn picross_rs_prepare_puzzle(
    size: u8, seed: u32, difficulty: u8, rows: *mut u32,
    row_counts: *mut u8, row_clues: *mut u8,
    col_counts: *mut u8, col_clues: *mut u8,
) -> bool {
    if rows.is_null() || row_counts.is_null() || row_clues.is_null()
        || col_counts.is_null() || col_clues.is_null() {
        return false;
    }
    let rows = &mut *(rows as *mut [u32; MAX_SIZE]);
    if !generate_puzzle(size as usize, seed, difficulty, rows) {
        return false;
    }
    let row_counts = core::slice::from_raw_parts_mut(row_counts, MAX_SIZE);
    let row_clues = &mut *(row_clues as *mut [[u8; MAX_SIZE]; MAX_SIZE]);
    let col_counts = core::slice::from_raw_parts_mut(col_counts, MAX_SIZE);
    let col_clues = &mut *(col_clues as *mut [[u8; MAX_SIZE]; MAX_SIZE]);
    extract_clues(rows, size as usize, row_counts, row_clues, col_counts, col_clues)
}

#[cfg(target_os = "none")]
#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    loop {}
}
