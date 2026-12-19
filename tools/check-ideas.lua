-- check-ideas.lua: verify one deep report per CSV catalog row.
-- Usage (from tam-ring/): lua tools/check-ideas.lua
-- Checks: file exists for every row, required sections, a verdict word,
-- minimum length. Prints problems and exits nonzero if any.
local csv_path = "ideas/linux-authorization-credential-programs-2026-12-19.csv"
local ideas_dir = "ideas"

local f = assert(io.open(csv_path, "rb"))
local data = f:read("*a"); f:close()
local rows, row, field, inq, i = {}, {}, "", false, 1
local function pushfield() row[#row + 1] = field; field = "" end
local function pushrow()
  if #row > 0 or field ~= "" then pushfield(); rows[#rows + 1] = row; row = {} end
end
while i <= #data do
  local c = data:sub(i, i)
  if inq then
    if c == '"' then
      if data:sub(i + 1, i + 1) == '"' then field = field .. '"'; i = i + 1 else inq = false end
    else field = field .. c end
  elseif c == '"' then inq = true
  elseif c == ',' then pushfield()
  elseif c == '\r' then
  elseif c == '\n' then pushrow()
  else field = field .. c end
  i = i + 1
end
pushrow()

local function slug(name)
  local s = name:lower()
  s = s:gsub("%s*%b()", ""):gsub("[^%w]+", "-"):gsub("^%-+", ""):gsub("%-+$", "")
  if name:match("^oo7%-daemon") then return "oo7-daemon" end
  if name:match("^oo7 crate") then return "oo7-crate" end
  if name:match("FdoSecrets") then return "keepassxc-fdo-secrets" end
  if name:match("^KWallet %(ksecretd") then return "kwallet" end
  if name:match("^KF6Wallet") then return "kf6wallet" end
  if name:find("grimsteel") then return "pass-secret-service-grimsteel" end
  if name:find("mdellweg") then return "pass-secret-service-mdellweg" end
  if name:match("kubelogin %(int128") then return "kubelogin-int128" end
  if name:match("kubelogin %(Azure") then return "kubelogin-azure" end
  if name:match("99designs") then return "99designs-keyring" end
  if name == "keyring (Python)" then return "python-keyring" end
  return s
end

local sections = { "## What it is", "## Ideas worth taking", "## Things to avoid", "## Where to look" }
local problems, seen = {}, {}
for r = 2, #rows do
  local name = rows[r][1] or "?"
  local s = slug(name)
  if seen[s] then problems[#problems + 1] = "duplicate slug " .. s .. " (" .. name .. ")" end
  seen[s] = true
  local path = ideas_dir .. "/" .. s .. ".md"
  local fh = io.open(path, "rb")
  if not fh then
    problems[#problems + 1] = "MISSING " .. path .. " (" .. name .. ")"
  else
    local text = fh:read("*a"); fh:close()
    for _, sec in ipairs(sections) do
      if not text:find(sec, 1, true) then
        problems[#problems + 1] = path .. ": missing section " .. sec
      end
    end
    if not (text:find("adopt", 1, true) or text:find("consider", 1, true) or text:find("reject", 1, true)) then
      problems[#problems + 1] = path .. ": no verdict word"
    end
    local lines = 0
    for _ in text:gmatch("\n") do lines = lines + 1 end
    if lines < 40 then problems[#problems + 1] = path .. ": only " .. lines .. " lines" end
  end
end

local n = 0
for _ in pairs(seen) do n = n + 1 end
print(string.format("catalog rows: %d, unique slugs: %d", #rows - 1, n))
if #problems == 0 then
  print("OK: every catalog row has a complete report")
else
  for _, p in ipairs(problems) do print("PROBLEM " .. p) end
  print(string.format("%d problem(s)", #problems))
  os.exit(1)
end
