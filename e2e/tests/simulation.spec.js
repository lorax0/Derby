import { expect, test } from "@playwright/test";

const year = (page) => page.locator("#year");
const unhappy = (page) => page.locator("#unhappy");
const segregation = (page) => page.locator("#segregation");
const status = (page) => page.locator("#status");

test.beforeEach(async ({ page }) => {
  await page.goto("/");
  await expect(page.locator("body")).toHaveAttribute("data-ready", "true");
});

test("starts with a random, mixed city", async ({ page }) => {
  await expect(year(page)).toHaveText("0");
  await expect(status(page)).toContainText("A random city.");
  await expect(segregation(page)).toHaveText(/^(4[5-9]|5[0-5])\.\d%$/);
});

test("matches the command line version for the same seed", async ({ page }) => {
  for (let i = 0; i < 20; i++) await page.click("#step");
  await expect(year(page)).toHaveText("20");
  await expect(unhappy(page)).toHaveText("5");
  await expect(segregation(page)).toHaveText("82.0%");
});

test("playing runs until everybody is happy", async ({ page }) => {
  await page.locator("input[name=speed]").fill("30");
  await page.click("#play");
  await expect(page.locator("#play")).toHaveText("Pause");
  await expect(status(page)).toContainText("everybody is happy", { timeout: 30_000 });
  await expect(page.locator("#play")).toHaveText("Play");
  await expect(unhappy(page)).toHaveText("0");
  const share = parseFloat(await segregation(page).textContent());
  expect(share).toBeGreaterThan(75);
});

test("a tolerant city is already happy", async ({ page }) => {
  await page.locator("input[name=tolerance]").fill("0");
  await expect(unhappy(page)).toHaveText("0");
  await expect(status(page)).toContainText("Everybody is happy already");
});

test("changing the seed gives a different city", async ({ page }) => {
  const before = await unhappy(page).textContent();
  await page.locator("input[name=seed]").fill("2");
  await expect(unhappy(page)).not.toHaveText(before);
  await page.locator("input[name=seed]").fill("1");
  await expect(unhappy(page)).toHaveText(before);
});

test("the address keeps the settings", async ({ page }) => {
  await page.locator("input[name=tolerance]").fill("70");
  await page.locator("input[name=seed]").fill("5");
  await expect(page).toHaveURL(/tolerance=70/);
  await expect(page).toHaveURL(/seed=5/);
  const unhappy = await page.locator("#unhappy").textContent();

  await page.goto(page.url());
  await expect(page.locator("body")).toHaveAttribute("data-ready", "true");
  await expect(page.locator("input[name=tolerance]")).toHaveValue("70");
  await expect(page.locator("#unhappy")).toHaveText(unhappy);
});

test("a link with bad values falls back to sensible ones", async ({ page }) => {
  await page.goto("/?tolerance=500&fans=abc&metric=hexagon&seed=-3");
  await expect(page.locator("body")).toHaveAttribute("data-ready", "true");
  await expect(page.locator("input[name=tolerance]")).toHaveValue("100");
  await expect(page.locator("input[name=fans]")).toHaveValue("2000");
  await expect(page.locator("select[name=metric]")).toHaveValue("circle");
  await expect(page.locator("input[name=seed]")).toHaveValue("1");
});

test("the Warsaw map shows the river and the pull setting", async ({ page }) => {
  await expect(page.locator("input[name=pull]")).toBeHidden();
  await page.selectOption("select[name=map]", "warsaw");
  await expect(page.locator("input[name=pull]")).toBeVisible();
  await expect(page).toHaveURL(/map=warsaw/);
  const river = await page.evaluate(() => {
    const canvas = document.getElementById("map");
    const row = canvas
      .getContext("2d")
      .getImageData(0, Math.round(canvas.height * 0.05), canvas.width, 1).data;
    let blue = 0;
    for (let i = 0; i < row.length; i += 4) {
      if (row[i + 2] > 200 && row[i] < 180 && row[i + 1] > 180) blue++;
    }
    return blue;
  });
  expect(river).toBeGreaterThan(5);
  await page.locator("input[name=speed]").fill("30");
  await page.click("#play");
  await expect(status(page)).toContainText("everybody is happy", { timeout: 30_000 });
});

test("the lattice model matches the command line version too", async ({ page }) => {
  await page.selectOption("select[name=model]", "lattice");
  await expect(page.locator("input[name=fans]")).toBeHidden();
  await expect(page.locator("input[name=vacancy]")).toBeVisible();
  await expect(page).toHaveURL(/model=lattice/);
  for (let i = 0; i < 5; i++) await page.click("#step");
  await expect(year(page)).toHaveText("5");
  await expect(unhappy(page)).toHaveText("13");
  await expect(segregation(page)).toHaveText("86.1%");
});

test("new city resets the year", async ({ page }) => {
  await page.click("#step");
  await expect(year(page)).toHaveText("1");
  await page.click("#reset");
  await expect(year(page)).toHaveText("0");
});
