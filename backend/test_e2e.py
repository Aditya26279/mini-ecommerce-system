import urllib.request
import urllib.parse
import json
import sys

BASE_URL = "http://localhost/cgi-bin/api.exe"
PASS_COUNT = 0
FAIL_COUNT = 0

def log(msg):
    print(f"--- {msg}")

def check(test_name, condition, error_msg=""):
    global PASS_COUNT, FAIL_COUNT
    if condition:
        print(f"  [PASS] {test_name}")
        PASS_COUNT += 1
    else:
        print(f"  [FAIL] {test_name} - {error_msg}")
        FAIL_COUNT += 1

def api_request(method, endpoint, payload=None, uid=None):
    url = f"{BASE_URL}{endpoint}"
    data = json.dumps(payload).encode('utf-8') if payload else None
    req = urllib.request.Request(url, data=data, method=method)
    req.add_header('Content-Type', 'application/json')
    if uid:
        req.add_header('X-User-Id', str(uid))
    try:
        with urllib.request.urlopen(req) as response:
            res_body = response.read().decode('utf-8')
            return json.loads(res_body)
    except urllib.error.HTTPError as e:
        res_body = e.read().decode('utf-8')
        try:
            return json.loads(res_body)
        except:
            return {"status": "error", "message": f"HTTP {e.code}"}
    except Exception as e:
        return {"status": "error", "message": str(e)}

import os

def run_tests():
    log("Starting End-to-End Integration Tests against Live XAMPP Server")
    db_paths = [
        r"C:\xampp\cgi-bin\data\ecommerce.db",
        r"C:\xampp\cgi-bin\data\ecommerce.db-shm",
        r"C:\xampp\cgi-bin\data\ecommerce.db-wal"
    ]
    for p in db_paths:
        if os.path.exists(p):
            os.remove(p)


    # ----- 1. AUTHENTICATION -----
    log("Testing Authentication Flow...")
    
    # Register Admin
    res = api_request("POST", "/register", {"username": "admin_e2e", "email": "admin@test.com", "password": "pass"})
    check("Register user (admin_e2e)", res.get("status") == "ok", res.get("message"))
    
    # Login Admin
    res_login = api_request("POST", "/login", {"username": "admin_e2e", "password": "pass"})
    check("Login user (admin_e2e)", res_login.get("status") == "ok", res_login.get("message"))
    admin_uid = res_login.get("id")
    check("User is assigned role=1 (Admin)", res_login.get("role") == 1, "Role is not 1")

    # Register Customer
    res = api_request("POST", "/register", {"username": "cust_e2e", "email": "cust@test.com", "password": "pass"})
    check("Register user (cust_e2e)", res.get("status") == "ok", res.get("message"))
    
    # Login Customer
    res_login_c = api_request("POST", "/login", {"username": "cust_e2e", "password": "pass"})
    check("Login user (cust_e2e)", res_login_c.get("status") == "ok", res_login_c.get("message"))
    cust_uid = res_login_c.get("id")

    # ----- 2. PRODUCT MANAGEMENT (ADMIN) -----
    log("Testing Admin Product Management...")
    
    # Add Product
    prod_payload = {
        "name": "E2E Test Laptop",
        "category": "Electronics",
        "price": 1299.99,
        "stock": 10
    }
    res = api_request("POST", "/products", prod_payload, uid=admin_uid)
    check("Admin adds product", res.get("status") == "ok", res.get("message"))
    prod_id = res.get("data", {}).get("id")

    # Unauth Add Product attempt
    res = api_request("POST", "/products", prod_payload, uid=cust_uid)
    check("Customer blocked from adding product", res.get("status") == "error", "Should be forbidden")

    # ----- 3. PRODUCT LISTING -----
    log("Testing Public Product Listing...")
    res = api_request("GET", "/products")
    check("List products successfully", res.get("status") == "ok", res.get("message"))
    
    has_laptop = any(p["id"] == prod_id and p["name"] == "E2E Test Laptop" for p in res.get("data", []))
    check("Test Laptop is present in listing", has_laptop, "Product ID not found in list")

    # ----- 4. CART INTEGRATION -----
    log("Testing Shopping Cart Flow...")
    
    res = api_request("POST", "/cart", {"product_id": prod_id, "quantity": 2}, uid=cust_uid)
    check("Customer adds product to cart", res.get("status") == "ok", res.get("message"))
    
    res = api_request("GET", "/cart", uid=cust_uid)
    check("Fetch customer cart", res.get("status") == "ok" and res.get("data", {}).get("item_count") == 1, res.get("message"))

    # ----- 5. CHECKOUT / ORDERS -----
    log("Testing Order Placement...")
    
    # Place order
    res = api_request("POST", "/orders", {"shipping_address": "123 Python E2E St, Test City"}, uid=cust_uid)
    check("Place checkout order", res.get("status") == "ok", res.get("message"))
    order_id = res.get("data", {}).get("id")

    # Verify Stock decremented
    res = api_request("GET", f"/products?id={prod_id}")
    new_stock = res.get("data", {}).get("stock", -1)
    check(f"Product stock decremented (expected 8, got {new_stock})", new_stock == 8, f"Stock mismatch: {new_stock}")

    # Verify empty cart
    res = api_request("GET", "/cart", uid=cust_uid)
    check("Cart is empty after checkout", res.get("data", {}).get("item_count") == 0, "Cart not empty")

    # Verify order history
    res = api_request("GET", "/orders", uid=cust_uid)
    has_order = any(o["id"] == order_id for o in res.get("data", []))
    check("Order appears in user history", has_order, "Order ID missing from history")

    print("\n" + "="*50)
    print(f"INTEGRATION TEST RESULTS: {PASS_COUNT} Passed | {FAIL_COUNT} Failed")
    print("="*50 + "\n")
    
    if FAIL_COUNT > 0:
        sys.exit(1)

if __name__ == "__main__":
    run_tests()
